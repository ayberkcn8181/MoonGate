#include "packagemanager.h"
#include "shell.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>

namespace {

QString lines(std::initializer_list<QString> parts)
{
    QStringList l;
    for (const QString &p : parts)
        if (!p.isEmpty())
            l << p;
    return l.join(QLatin1Char('\n'));
}

// ---------------------------------------------------------------- pacman ----
class Pacman final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("pacman"); }

    QString installScript(const QStringList &pkgs) const override
    {
        return filteredInstall(pkgs, QStringLiteral("pacman -Si \"$p\""),
                               QStringLiteral("pacman -S --needed --noconfirm"));
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("pacman -Rns --noconfirm ") + Shell::quoteList(pkgs);
    }
    QString updateScript() const override { return QStringLiteral("pacman -Syu --noconfirm"); }
    QString refreshScript() const override
    {
        // Rank mirrors with whatever tool the distro provides, then force a db sync.
        return lines({
            QStringLiteral("if command -v cachyos-rate-mirrors >/dev/null 2>&1; then cachyos-rate-mirrors"),
            QStringLiteral("elif command -v pacman-mirrors >/dev/null 2>&1; then pacman-mirrors --fasttrack"),
            QStringLiteral("elif command -v eos-rankmirrors >/dev/null 2>&1; then eos-rankmirrors"),
            QStringLiteral("elif command -v rate-mirrors >/dev/null 2>&1; then "
                           "rate-mirrors --allow-root --save /etc/pacman.d/mirrorlist arch"),
            QStringLiteral("elif command -v reflector >/dev/null 2>&1; then "
                           "reflector --latest 20 --protocol https --sort rate --save /etc/pacman.d/mirrorlist"),
            QStringLiteral("else ") + Shell::echo(QCoreApplication::translate("PackageManager", "No mirror ranking tool found, only refreshing databases.")),
            QStringLiteral("fi"),
            QStringLiteral("pacman -Syy"),
        });
    }
    QString cleanCacheScript() const override { return QStringLiteral("pacman -Sc --noconfirm"); }
    QString removeLockScript() const override
    {
        return lines({refuseIfRunning({QStringLiteral("pacman")}),
                      QStringLiteral("rm -fv /var/lib/pacman/db.lck")});
    }
    QString keyringScript() const override
    {
        return lines({
            QStringLiteral("KR=$(pacman -Qq | grep -E -- '-keyring$' || true)"),
            QStringLiteral("[ -n \"$KR\" ] || KR=archlinux-keyring"),
            QStringLiteral("pacman -Sy --noconfirm $KR"),
            QStringLiteral("pacman-key --init"),
            QStringLiteral("pacman-key --populate"),
        });
    }
    QString orphansScript() const override
    {
        return lines({
            QStringLiteral("ORPH=$(pacman -Qtdq || true)"),
            QStringLiteral("if [ -n \"$ORPH\" ]; then pacman -Rns --noconfirm $ORPH; else ")
                + Shell::echo(QCoreApplication::translate("PackageManager", "No orphan packages found.")) + QStringLiteral("; fi"),
        });
    }
    QString repairScript() const override { return QStringLiteral("pacman -Dk"); }
    QSet<QString> queryInstalled() const override
    {
        return linesToSet(Shell::run(QStringLiteral("pacman"), {QStringLiteral("-Qq")}).out);
    }
};

// ------------------------------------------------------------------- apt ----
class Apt final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("apt"); }

    static QString env() { return QStringLiteral("export DEBIAN_FRONTEND=noninteractive"); }

    QString installScript(const QStringList &pkgs) const override
    {
        return lines({env(), QStringLiteral("apt-get update"),
                      filteredInstall(pkgs, QStringLiteral("apt-cache show \"$p\""),
                                      QStringLiteral("apt-get install -y"))});
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return lines({env(), QStringLiteral("apt-get remove -y ") + Shell::quoteList(pkgs)});
    }
    QString updateScript() const override
    {
        return lines({env(), QStringLiteral("apt-get update"), QStringLiteral("apt-get -y full-upgrade")});
    }
    QString refreshScript() const override { return QStringLiteral("apt-get update"); }
    QString cleanCacheScript() const override
    {
        return lines({QStringLiteral("apt-get clean"), QStringLiteral("apt-get -y autoclean")});
    }
    QString removeLockScript() const override
    {
        return lines({
            env(),
            refuseIfRunning({QStringLiteral("apt"), QStringLiteral("apt-get"), QStringLiteral("dpkg"),
                             QStringLiteral("unattended-upgr")}),
            QStringLiteral("rm -fv /var/lib/dpkg/lock-frontend /var/lib/dpkg/lock "
                           "/var/cache/apt/archives/lock /var/lib/apt/lists/lock"),
            QStringLiteral("dpkg --configure -a"),
        });
    }
    QString keyringScript() const override
    {
        return lines({
            env(),
            QStringLiteral("KR=$(dpkg-query -W -f='${Package}\\n' | grep -E -- '(archive-keyring|^ubuntu-keyring)$' || true)"),
            QStringLiteral("if [ -n \"$KR\" ]; then apt-get install --reinstall -y $KR; else ")
                + Shell::echo(QCoreApplication::translate("PackageManager", "No keyring packages found.")) + QStringLiteral("; fi"),
            QStringLiteral("apt-get update"),
        });
    }
    QString orphansScript() const override
    {
        return lines({env(), QStringLiteral("apt-get -y autoremove --purge")});
    }
    QString repairScript() const override
    {
        return lines({env(), QStringLiteral("dpkg --configure -a"), QStringLiteral("apt-get -y -f install")});
    }
    QSet<QString> queryInstalled() const override
    {
        const auto r = Shell::run(QStringLiteral("dpkg-query"),
                                  {QStringLiteral("-W"), QStringLiteral("-f=${db:Status-Status} ${Package}\\n")});
        QSet<QString> set;
        for (const QString &line : r.out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const auto parts = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (parts.size() == 2 && parts.at(0) == QLatin1String("installed"))
                set.insert(parts.at(1));
        }
        return set;
    }
};

// ------------------------------------------------------------------- dnf ----
class Dnf final : public PackageManager
{
public:
    explicit Dnf(const DistroInfo &d)
        : PackageManager(d)
    {
        const QFileInfo dnf(QStringLiteral("/usr/bin/dnf"));
        m_dnf5 = QFileInfo::exists(QStringLiteral("/usr/bin/dnf5"))
                 && (!dnf.exists() || dnf.symLinkTarget().endsWith(QLatin1String("dnf5")));
    }
    QString name() const override { return m_dnf5 ? QStringLiteral("dnf5") : QStringLiteral("dnf"); }

    QString installScript(const QStringList &pkgs) const override
    {
        // Missing packages (e.g. RPM Fusion not enabled) are skipped instead of failing.
        const QString skip = m_dnf5 ? QStringLiteral("--skip-unavailable") : QStringLiteral("--setopt=strict=0");
        return QStringLiteral("dnf install -y ") + skip + QLatin1Char(' ') + Shell::quoteList(pkgs);
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("dnf remove -y ") + Shell::quoteList(pkgs);
    }
    QString updateScript() const override { return QStringLiteral("dnf upgrade -y --refresh"); }
    QString refreshScript() const override { return QStringLiteral("dnf makecache --refresh"); }
    QString cleanCacheScript() const override { return QStringLiteral("dnf clean all"); }
    QString removeLockScript() const override
    {
        return lines({refuseIfRunning({QStringLiteral("dnf"), QStringLiteral("dnf5"), QStringLiteral("rpm"),
                                       QStringLiteral("dnf-automatic")}),
                      QStringLiteral("rm -fv /var/lib/rpm/.rpm.lock /var/lib/dnf/rpmdb_lock.pid /var/cache/dnf/*.pid")});
    }
    QString keyringScript() const override
    {
        return lines({
            QStringLiteral("KR=$(rpm -qa --qf '%{NAME}\\n' | grep -E -- '-gpg-keys$' || true)"),
            QStringLiteral("if [ -n \"$KR\" ]; then dnf reinstall -y $KR; else ")
                + Shell::echo(QCoreApplication::translate("PackageManager", "No keyring packages found.")) + QStringLiteral("; fi"),
        });
    }
    QString orphansScript() const override { return QStringLiteral("dnf autoremove -y"); }
    QString repairScript() const override { return QStringLiteral("rpm --rebuilddb"); }
    QSet<QString> queryInstalled() const override
    {
        return linesToSet(Shell::run(QStringLiteral("rpm"), {QStringLiteral("-qa"), QStringLiteral("--qf"),
                                                              QStringLiteral("%{NAME}\\n")}, 30000).out);
    }

private:
    bool m_dnf5 = false;
};

// ------------------------------------------------------------- rpm-ostree ----
class RpmOstree final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("rpm-ostree"); }
    bool needsReboot() const override { return true; }

    QString installScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("rpm-ostree install --idempotent ") + Shell::quoteList(pkgs);
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("rpm-ostree uninstall ") + Shell::quoteList(pkgs);
    }
    QString updateScript() const override { return QStringLiteral("rpm-ostree upgrade"); }
    QString refreshScript() const override { return QStringLiteral("rpm-ostree refresh-md --force"); }
    QString cleanCacheScript() const override { return QStringLiteral("rpm-ostree cleanup -b -m"); }
    QString repairScript() const override { return QStringLiteral("rpm-ostree cleanup -p"); }
    QSet<QString> queryInstalled() const override
    {
        return linesToSet(Shell::run(QStringLiteral("rpm"), {QStringLiteral("-qa"), QStringLiteral("--qf"),
                                                              QStringLiteral("%{NAME}\\n")}, 30000).out);
    }
};

// ---------------------------------------------------------------- zypper ----
class Zypper final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("zypper"); }

    bool rolling() const
    {
        const QString id = m_distro.id;
        return id.contains(QLatin1String("tumbleweed")) || id.contains(QLatin1String("slowroll"))
               || id.contains(QLatin1String("microos")) || id.contains(QLatin1String("aeon"))
               || id.contains(QLatin1String("kalpa"));
    }
    QString installScript(const QStringList &pkgs) const override
    {
        return filteredInstall(pkgs, QStringLiteral("zypper -q -n search -x \"$p\""),
                               QStringLiteral("zypper -n install --auto-agree-with-licenses"));
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("zypper -n remove --clean-deps ") + Shell::quoteList(pkgs);
    }
    QString updateScript() const override
    {
        return rolling() ? QStringLiteral("zypper -n dup --auto-agree-with-licenses")
                         : QStringLiteral("zypper -n update --auto-agree-with-licenses");
    }
    QString refreshScript() const override { return QStringLiteral("zypper -n refresh -f"); }
    QString cleanCacheScript() const override { return QStringLiteral("zypper clean --all"); }
    QString removeLockScript() const override
    {
        return lines({refuseIfRunning({QStringLiteral("zypper"), QStringLiteral("packagekitd")}),
                      QStringLiteral("rm -fv /run/zypp.pid")});
    }
    QString keyringScript() const override
    {
        return QStringLiteral("zypper -n --gpg-auto-import-keys refresh -f");
    }
    QString repairScript() const override { return QStringLiteral("zypper -n verify"); }
    QSet<QString> queryInstalled() const override
    {
        return linesToSet(Shell::run(QStringLiteral("rpm"), {QStringLiteral("-qa"), QStringLiteral("--qf"),
                                                              QStringLiteral("%{NAME}\\n")}, 30000).out);
    }
};

// ------------------------------------------------------------------ xbps ----
class Xbps final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("xbps"); }

    QString installScript(const QStringList &pkgs) const override
    {
        return lines({QStringLiteral("xbps-install -S"),
                      filteredInstall(pkgs, QStringLiteral("xbps-query -R \"$p\""), QStringLiteral("xbps-install -y"))});
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("xbps-remove -Ry ") + Shell::quoteList(pkgs);
    }
    QString updateScript() const override
    {
        return lines({QStringLiteral("xbps-install -Syu xbps"), QStringLiteral("xbps-install -yu")});
    }
    QString refreshScript() const override { return QStringLiteral("xbps-install -S"); }
    QString cleanCacheScript() const override { return QStringLiteral("xbps-remove -Oy"); }
    QString orphansScript() const override { return QStringLiteral("xbps-remove -oy"); }
    QString repairScript() const override { return QStringLiteral("xbps-pkgdb -a"); }
    QSet<QString> queryInstalled() const override
    {
        // Lines look like: "ii bash-5.2.21_1   GNU Bourne Again Shell"
        QSet<QString> set;
        const auto out = Shell::run(QStringLiteral("xbps-query"), {QStringLiteral("-l")}).out;
        for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const auto cols = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (cols.size() < 2)
                continue;
            const QString &pkgver = cols.at(1);
            const int dash = pkgver.lastIndexOf(QLatin1Char('-'));
            if (dash > 0)
                set.insert(pkgver.left(dash));
        }
        return set;
    }
};

// ------------------------------------------------------------------- apk ----
class Apk final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("apk"); }

    QString installScript(const QStringList &pkgs) const override
    {
        return lines({QStringLiteral("apk update"),
                      filteredInstall(pkgs, QStringLiteral("apk search -e \"$p\" | grep -q ."),
                                      QStringLiteral("apk add"))});
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("apk del ") + Shell::quoteList(pkgs);
    }
    QString updateScript() const override
    {
        return lines({QStringLiteral("apk update"), QStringLiteral("apk upgrade")});
    }
    QString refreshScript() const override { return QStringLiteral("apk update"); }
    QString cleanCacheScript() const override { return QStringLiteral("apk cache clean || true"); }
    QString removeLockScript() const override
    {
        return lines({refuseIfRunning({QStringLiteral("apk")}), QStringLiteral("rm -fv /lib/apk/db/lock")});
    }
    QString keyringScript() const override { return QStringLiteral("apk fix alpine-keys"); }
    QString repairScript() const override { return QStringLiteral("apk fix"); }
    QSet<QString> queryInstalled() const override
    {
        return linesToSet(Shell::run(QStringLiteral("apk"), {QStringLiteral("info")}).out);
    }
};

// ----------------------------------------------------------------- eopkg ----
class Eopkg final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("eopkg"); }

    QString installScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("eopkg install -y ") + Shell::quoteList(pkgs);
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("eopkg remove -y ") + Shell::quoteList(pkgs);
    }
    QString updateScript() const override { return QStringLiteral("eopkg upgrade -y"); }
    QString refreshScript() const override { return QStringLiteral("eopkg update-repo"); }
    QString cleanCacheScript() const override { return QStringLiteral("eopkg delete-cache"); }
    QString orphansScript() const override { return QStringLiteral("eopkg remove-orphans -y"); }
    QString repairScript() const override { return QStringLiteral("eopkg rebuild-db -y"); }
    QSet<QString> queryInstalled() const override
    {
        static const QRegularExpression ansi(QStringLiteral("\x1b\\[[0-9;]*m"));
        QSet<QString> set;
        QString out = Shell::run(QStringLiteral("eopkg"), {QStringLiteral("list-installed")}).out;
        out.remove(ansi);
        for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QString first = line.section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
            if (!first.isEmpty())
                set.insert(first);
        }
        return set;
    }
};

// ---------------------------------------------------------------- portage ----
class Portage final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("portage"); }

    QString installScript(const QStringList &pkgs) const override
    {
        return QStringLiteral("emerge --ask=n --noreplace ") + Shell::quoteList(pkgs);
    }
    QString removeScript(const QStringList &pkgs) const override
    {
        return lines({QStringLiteral("emerge --ask=n --deselect ") + Shell::quoteList(pkgs),
                      QStringLiteral("emerge --ask=n --depclean")});
    }
    QString updateScript() const override
    {
        return lines({QStringLiteral("emerge --sync"), QStringLiteral("emerge --ask=n -uDN @world")});
    }
    QString refreshScript() const override { return QStringLiteral("emerge --sync"); }
    QString cleanCacheScript() const override
    {
        return QStringLiteral("if command -v eclean-dist >/dev/null 2>&1; then eclean-dist -d; else ")
               + Shell::echo(QCoreApplication::translate("PackageManager", "eclean-dist (app-portage/gentoolkit) is not installed.")) + QStringLiteral("; exit 1; fi");
    }
    QString orphansScript() const override { return QStringLiteral("emerge --ask=n --depclean"); }
    QString repairScript() const override { return QStringLiteral("emerge --ask=n @preserved-rebuild"); }
    QSet<QString> queryInstalled() const override
    {
        // /var/db/pkg/<category>/<name>-<version>
        static const QRegularExpression ver(QStringLiteral("^(.+?)-(\\d[^-]*)(-r\\d+)?$"));
        QSet<QString> set;
        const QDir db(QStringLiteral("/var/db/pkg"));
        for (const QString &cat : db.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            const QDir catDir(db.filePath(cat));
            for (const QString &pv : catDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                const auto m = ver.match(pv);
                set.insert(cat + QLatin1Char('/') + (m.hasMatch() ? m.captured(1) : pv));
            }
        }
        return set;
    }
};

// ------------------------------------------------------------------ nixos ----
class Nix final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("nix"); }
    bool supportsNative() const override { return false; } // declarative configuration
    QString installScript(const QStringList &) const override { return {}; }
    QString removeScript(const QStringList &) const override { return {}; }
    QString updateScript() const override { return QStringLiteral("nixos-rebuild switch --upgrade"); }
    QString refreshScript() const override { return QStringLiteral("nix-channel --update"); }
    QString cleanCacheScript() const override { return QStringLiteral("nix-collect-garbage -d"); }
    QString repairScript() const override { return QStringLiteral("nix-store --verify --check-contents --repair"); }
    QSet<QString> queryInstalled() const override { return {}; }
};

// --------------------------------------------------------------- fallback ----
class NoPackageManager final : public PackageManager
{
public:
    using PackageManager::PackageManager;
    QString name() const override { return QStringLiteral("-"); }
    bool supportsNative() const override { return false; }
    QString installScript(const QStringList &) const override { return {}; }
    QString removeScript(const QStringList &) const override { return {}; }
    QString updateScript() const override { return {}; }
    QSet<QString> queryInstalled() const override { return {}; }
};

} // namespace

PackageManager::PackageManager(DistroInfo distro)
    : m_distro(std::move(distro))
{
}

QString PackageManager::filteredInstall(const QStringList &pkgs, const QString &check, const QString &install)
{
    return lines({
        QStringLiteral("PKGS=''"),
        QStringLiteral("for p in ") + Shell::quoteList(pkgs) + QStringLiteral("; do"),
        QStringLiteral("  if ") + check + QStringLiteral(" >/dev/null 2>&1; then PKGS=\"$PKGS $p\"; else printf '%s %s\\n' ")
            + Shell::quote(QCoreApplication::translate("PackageManager", "==> Not found in the repositories, skipping:")) + QStringLiteral(" \"$p\"; fi"),
        QStringLiteral("done"),
        QStringLiteral("if [ -n \"$PKGS\" ]; then ") + install + QStringLiteral(" $PKGS; else ")
            + Shell::echo(QCoreApplication::translate("PackageManager", "==> Nothing to install.")) + QStringLiteral("; fi"),
    });
}

QString PackageManager::refuseIfRunning(const QStringList &processes)
{
    QStringList checks;
    for (const QString &p : processes)
        checks << QStringLiteral("pgrep -x ") + Shell::quote(p) + QStringLiteral(" >/dev/null");
    return QStringLiteral("if ") + checks.join(QStringLiteral(" || ")) + QStringLiteral("; then ")
           + Shell::echo(QCoreApplication::translate("PackageManager", "The package manager is currently running. Wait for it to finish and try again."))
           + QStringLiteral("; exit 1; fi");
}

QSet<QString> PackageManager::linesToSet(const QString &text)
{
    QSet<QString> set;
    for (const QString &line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QString t = line.trimmed();
        if (!t.isEmpty())
            set.insert(t);
    }
    return set;
}

std::unique_ptr<PackageManager> PackageManager::create(const DistroInfo &d)
{
    if (d.immutable && Shell::commandExists(QStringLiteral("rpm-ostree")))
        return std::make_unique<RpmOstree>(d);

    switch (d.family) {
    case Family::Arch: return std::make_unique<Pacman>(d);
    case Family::Debian: return std::make_unique<Apt>(d);
    case Family::Fedora: return std::make_unique<Dnf>(d);
    case Family::Suse: return std::make_unique<Zypper>(d);
    case Family::Void: return std::make_unique<Xbps>(d);
    case Family::Alpine: return std::make_unique<Apk>(d);
    case Family::Solus: return std::make_unique<Eopkg>(d);
    case Family::Gentoo: return std::make_unique<Portage>(d);
    case Family::NixOS: return std::make_unique<Nix>(d);
    case Family::Unknown: break;
    }
    return std::make_unique<NoPackageManager>(d);
}
