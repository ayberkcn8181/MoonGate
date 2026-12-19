#include "distro.h"
#include "shell.h"

#include <QFile>
#include <QHash>

namespace {

QHash<QString, QString> parseOsRelease()
{
    QString text = Shell::readFile(QStringLiteral("/etc/os-release"));
    if (text.isEmpty())
        text = Shell::readFile(QStringLiteral("/usr/lib/os-release"));

    QHash<QString, QString> map;
    const auto lines = text.split(QLatin1Char('\n'));
    for (QString line : lines) {
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0)
            continue;
        const QString key = line.left(eq);
        QString value = line.mid(eq + 1).trimmed();
        if (value.size() >= 2 && (value.front() == QLatin1Char('"') || value.front() == QLatin1Char('\''))
            && value.back() == value.front()) {
            value = value.mid(1, value.size() - 2);
        }
        value.replace(QStringLiteral("\\\""), QStringLiteral("\""));
        value.replace(QStringLiteral("\\$"), QStringLiteral("$"));
        value.replace(QStringLiteral("\\`"), QStringLiteral("`"));
        value.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
        map.insert(key, value);
    }
    return map;
}

Family familyFromId(const QString &id)
{
    static const QHash<QString, Family> table = {
        // Arch based
        {QStringLiteral("arch"), Family::Arch},
        {QStringLiteral("archarm"), Family::Arch},
        {QStringLiteral("cachyos"), Family::Arch},
        {QStringLiteral("manjaro"), Family::Arch},
        {QStringLiteral("endeavouros"), Family::Arch},
        {QStringLiteral("garuda"), Family::Arch},
        {QStringLiteral("artix"), Family::Arch},
        {QStringLiteral("arcolinux"), Family::Arch},
        {QStringLiteral("rebornos"), Family::Arch},
        {QStringLiteral("steamos"), Family::Arch},
        // Debian based
        {QStringLiteral("debian"), Family::Debian},
        {QStringLiteral("ubuntu"), Family::Debian},
        {QStringLiteral("linuxmint"), Family::Debian},
        {QStringLiteral("pop"), Family::Debian},
        {QStringLiteral("elementary"), Family::Debian},
        {QStringLiteral("zorin"), Family::Debian},
        {QStringLiteral("kali"), Family::Debian},
        {QStringLiteral("neon"), Family::Debian},
        {QStringLiteral("mx"), Family::Debian},
        {QStringLiteral("pardus"), Family::Debian},
        {QStringLiteral("raspbian"), Family::Debian},
        // Fedora / RHEL based
        {QStringLiteral("fedora"), Family::Fedora},
        {QStringLiteral("nobara"), Family::Fedora},
        {QStringLiteral("ultramarine"), Family::Fedora},
        {QStringLiteral("rhel"), Family::Fedora},
        {QStringLiteral("centos"), Family::Fedora},
        {QStringLiteral("rocky"), Family::Fedora},
        {QStringLiteral("almalinux"), Family::Fedora},
        {QStringLiteral("bazzite"), Family::Fedora},
        // SUSE
        {QStringLiteral("suse"), Family::Suse},
        {QStringLiteral("opensuse"), Family::Suse},
        {QStringLiteral("opensuse-tumbleweed"), Family::Suse},
        {QStringLiteral("opensuse-leap"), Family::Suse},
        {QStringLiteral("opensuse-slowroll"), Family::Suse},
        {QStringLiteral("sles"), Family::Suse},
        // Others
        {QStringLiteral("void"), Family::Void},
        {QStringLiteral("alpine"), Family::Alpine},
        {QStringLiteral("postmarketos"), Family::Alpine},
        {QStringLiteral("solus"), Family::Solus},
        {QStringLiteral("gentoo"), Family::Gentoo},
        {QStringLiteral("nixos"), Family::NixOS},
    };
    if (auto it = table.constFind(id); it != table.constEnd())
        return *it;
    if (id.startsWith(QStringLiteral("opensuse")))
        return Family::Suse;
    return Family::Unknown;
}

Family familyFromBinaries()
{
    if (Shell::commandExists(QStringLiteral("pacman")))
        return Family::Arch;
    if (Shell::commandExists(QStringLiteral("apt-get")))
        return Family::Debian;
    if (Shell::commandExists(QStringLiteral("dnf")) || Shell::commandExists(QStringLiteral("rpm-ostree")))
        return Family::Fedora;
    if (Shell::commandExists(QStringLiteral("zypper")))
        return Family::Suse;
    if (Shell::commandExists(QStringLiteral("xbps-install")))
        return Family::Void;
    if (Shell::commandExists(QStringLiteral("apk")))
        return Family::Alpine;
    if (Shell::commandExists(QStringLiteral("eopkg")))
        return Family::Solus;
    if (Shell::commandExists(QStringLiteral("emerge")))
        return Family::Gentoo;
    if (Shell::commandExists(QStringLiteral("nixos-rebuild")))
        return Family::NixOS;
    return Family::Unknown;
}

}

QString DistroInfo::familyKey(Family f)
{
    switch (f) {
    case Family::Arch: return QStringLiteral("arch");
    case Family::Debian: return QStringLiteral("debian");
    case Family::Fedora: return QStringLiteral("fedora");
    case Family::Suse: return QStringLiteral("suse");
    case Family::Void: return QStringLiteral("void");
    case Family::Alpine: return QStringLiteral("alpine");
    case Family::Solus: return QStringLiteral("solus");
    case Family::Gentoo: return QStringLiteral("gentoo");
    case Family::NixOS: return QStringLiteral("nixos");
    case Family::Unknown: break;
    }
    return QStringLiteral("unknown");
}

QString DistroInfo::familyKey() const
{
    return familyKey(family);
}

QStringList DistroInfo::lookupKeys() const
{
    QStringList keys;
    auto add = [&keys](const QString &k) {
        if (!k.isEmpty() && !keys.contains(k))
            keys << k;
    };
    add(id);
    for (const QString &like : idLike)
        add(like);
    add(familyKey());
    return keys;
}

DistroInfo DistroInfo::detect()
{
    const auto os = parseOsRelease();
    DistroInfo d;
    d.id = os.value(QStringLiteral("ID")).toLower();
    d.idLike = os.value(QStringLiteral("ID_LIKE")).toLower().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    d.name = os.value(QStringLiteral("NAME"), QStringLiteral("Linux"));
    d.prettyName = os.value(QStringLiteral("PRETTY_NAME"), d.name);
    d.version = os.value(QStringLiteral("VERSION"));
    d.versionId = os.value(QStringLiteral("VERSION_ID"));
    d.variant = os.value(QStringLiteral("VARIANT"));
    d.logo = os.value(QStringLiteral("LOGO"));
    d.homeUrl = os.value(QStringLiteral("HOME_URL"));
    d.documentationUrl = os.value(QStringLiteral("DOCUMENTATION_URL"));
    d.supportUrl = os.value(QStringLiteral("SUPPORT_URL"));
    d.bugReportUrl = os.value(QStringLiteral("BUG_REPORT_URL"));
    d.privacyPolicyUrl = os.value(QStringLiteral("PRIVACY_POLICY_URL"));

    d.family = familyFromId(d.id);
    for (int i = 0; d.family == Family::Unknown && i < d.idLike.size(); ++i)
        d.family = familyFromId(d.idLike.at(i));
    if (d.family == Family::Unknown)
        d.family = familyFromBinaries();

    d.immutable = QFile::exists(QStringLiteral("/run/ostree-booted"));
    return d;
}
