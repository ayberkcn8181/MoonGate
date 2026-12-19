#include "tweakspage.h"
#include "core/appcontext.h"
#include "core/shell.h"
#include "rundialog.h"
#include "widgets.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {

// Static description of a service toggle. Service and package names are looked
// up with keys "<init>:<distro key>" first, then "<init>"; packages by distro key.
struct TweakDef {
    const char *id;
    const char *title;
    const char *description;
    bool user;
    QHash<QString, QString> services;
    QHash<QString, QStringList> packages;
};

QList<TweakDef> tweakDefinitions()
{
    const QString sd = QStringLiteral("systemd"), orc = QStringLiteral("openrc"), rn = QStringLiteral("runit");
    auto all = [](const QString &pkg) {
        QHash<QString, QStringList> h;
        for (const char *k : {"arch", "debian", "fedora", "suse", "void", "alpine", "solus"})
            h.insert(QLatin1String(k), {pkg});
        return h;
    };

    QList<TweakDef> defs;

    auto bt = all(QStringLiteral("bluez"));
    bt.insert(QStringLiteral("arch"), {QStringLiteral("bluez"), QStringLiteral("bluez-utils")});
    bt.insert(QStringLiteral("gentoo"), {QStringLiteral("net-wireless/bluez")});
    defs << TweakDef{"bluetooth", QT_TRANSLATE_NOOP("TweaksPage", "Bluetooth"),
                     QT_TRANSLATE_NOOP("TweaksPage", "Bluetooth support for headphones, mice, controllers and other devices."),
                     false,
                     {{sd, QStringLiteral("bluetooth")}, {orc, QStringLiteral("bluetooth")}, {rn, QStringLiteral("bluetoothd")}},
                     bt};

    auto cups = all(QStringLiteral("cups"));
    cups.insert(QStringLiteral("gentoo"), {QStringLiteral("net-print/cups")});
    defs << TweakDef{"printing", QT_TRANSLATE_NOOP("TweaksPage", "Printing (CUPS)"),
                     QT_TRANSLATE_NOOP("TweaksPage", "Print service required for local and network printers."),
                     false,
                     {{sd, QStringLiteral("cups")}, {orc, QStringLiteral("cupsd")}, {rn, QStringLiteral("cupsd")}},
                     cups};

    // ufw on Debian/Ubuntu/Arch-like systems, firewalld on Fedora/SUSE.
    QHash<QString, QStringList> fw = {
        {QStringLiteral("arch"), {QStringLiteral("ufw")}},       {QStringLiteral("debian"), {QStringLiteral("ufw")}},
        {QStringLiteral("void"), {QStringLiteral("ufw")}},       {QStringLiteral("gentoo"), {QStringLiteral("net-firewall/ufw")}},
        {QStringLiteral("alpine"), {QStringLiteral("ufw")}},     {QStringLiteral("fedora"), {QStringLiteral("firewalld")}},
        {QStringLiteral("suse"), {QStringLiteral("firewalld")}}, {QStringLiteral("solus"), {QStringLiteral("ufw")}},
    };
    defs << TweakDef{"firewall", QT_TRANSLATE_NOOP("TweaksPage", "Firewall"),
                     QT_TRANSLATE_NOOP("TweaksPage", "Blocks unsolicited incoming connections (ufw or firewalld)."),
                     false,
                     {{sd, QStringLiteral("ufw")},
                      {sd + QStringLiteral(":fedora"), QStringLiteral("firewalld")},
                      {sd + QStringLiteral(":suse"), QStringLiteral("firewalld")},
                      {orc, QStringLiteral("ufw")},
                      {rn, QStringLiteral("ufw")}},
                     fw};

    auto ssh = all(QStringLiteral("openssh-server"));
    ssh.insert(QStringLiteral("arch"), {QStringLiteral("openssh")});
    ssh.insert(QStringLiteral("void"), {QStringLiteral("openssh")});
    ssh.insert(QStringLiteral("alpine"), {QStringLiteral("openssh")});
    ssh.insert(QStringLiteral("gentoo"), {QStringLiteral("net-misc/openssh")});
    defs << TweakDef{"ssh", QT_TRANSLATE_NOOP("TweaksPage", "SSH server"),
                     QT_TRANSLATE_NOOP("TweaksPage", "Allows logging in to this computer remotely over SSH."),
                     false,
                     {{sd, QStringLiteral("sshd")},
                      {sd + QStringLiteral(":debian"), QStringLiteral("ssh")},
                      {orc, QStringLiteral("sshd")},
                      {rn, QStringLiteral("sshd")}},
                     ssh};

    defs << TweakDef{"fstrim", QT_TRANSLATE_NOOP("TweaksPage", "Periodic SSD TRIM"),
                     QT_TRANSLATE_NOOP("TweaksPage", "Runs fstrim weekly to keep SSD performance high."),
                     false,
                     {{sd, QStringLiteral("fstrim.timer")}},
                     {}};

    defs << TweakDef{"oomd", QT_TRANSLATE_NOOP("TweaksPage", "systemd-oomd"),
                     QT_TRANSLATE_NOOP("TweaksPage", "Kills runaway processes early when the system runs out of memory, keeping it responsive."),
                     false,
                     {{sd, QStringLiteral("systemd-oomd")}},
                     {{QStringLiteral("debian"), {QStringLiteral("systemd-oomd")}},
                      {QStringLiteral("fedora"), {QStringLiteral("systemd-oomd-defaults")}}}};

    defs << TweakDef{"ppd", QT_TRANSLATE_NOOP("TweaksPage", "Power profiles daemon"),
                     QT_TRANSLATE_NOOP("TweaksPage", "Lets the desktop switch between power saver, balanced and performance modes."),
                     false,
                     {{sd, QStringLiteral("power-profiles-daemon")}},
                     all(QStringLiteral("power-profiles-daemon"))};

    auto psd = all(QStringLiteral("profile-sync-daemon"));
    psd.remove(QStringLiteral("alpine"));
    psd.remove(QStringLiteral("solus"));
    defs << TweakDef{"psd", QT_TRANSLATE_NOOP("TweaksPage", "Profile-sync-daemon"),
                     QT_TRANSLATE_NOOP("TweaksPage", "Keeps browser profiles in RAM for a faster browser and fewer disk writes."),
                     true,
                     {{sd, QStringLiteral("psd")}},
                     psd};

    defs << TweakDef{"nm-wait", QT_TRANSLATE_NOOP("TweaksPage", "Wait for network at boot"),
                     QT_TRANSLATE_NOOP("TweaksPage", "NetworkManager-wait-online delays boot until the network is up. Disabling it usually speeds up booting."),
                     false,
                     {{sd, QStringLiteral("NetworkManager-wait-online")}},
                     {}};
    return defs;
}

struct DnsPreset {
    const char *name;
    const char *v4;
    const char *v6;
};

const DnsPreset dnsPresets[] = {
    {QT_TRANSLATE_NOOP("TweaksPage", "Automatic (from router / DHCP)"), "", ""},
    {"Cloudflare (1.1.1.1)", "1.1.1.1 1.0.0.1", "2606:4700:4700::1111 2606:4700:4700::1001"},
    {"Google (8.8.8.8)", "8.8.8.8 8.8.4.4", "2001:4860:4860::8888 2001:4860:4860::8844"},
    {"Quad9 (9.9.9.9)", "9.9.9.9 149.112.112.112", "2620:fe::fe 2620:fe::9"},
    {"AdGuard (94.140.14.14)", "94.140.14.14 94.140.15.15", "2a10:50c0::ad1:ff 2a10:50c0::ad2:ff"},
    {"OpenDNS (208.67.222.222)", "208.67.222.222 208.67.220.220", "2620:119:35::35 2620:119:53::53"},
};

const char *activeConnectionsScript =
    "UUIDS=$(nmcli -t -f UUID,TYPE connection show --active | "
    "awk -F: '$2==\"802-3-ethernet\" || $2==\"802-11-wireless\" {print $1}')";

}

TweaksPage::TweaksPage(AppContext &ctx, QWidget *parent)
    : QWidget(parent)
    , m_ctx(ctx)
{
    buildTweaks();

    QWidget *content = Ui::scrollPage(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    layout->addWidget(Ui::titleLabel(tr("Tweaks"), content));
    layout->addWidget(Ui::mutedLabel(
        tr("Enable or disable system services with one click. Missing packages are installed automatically when you enable a feature."),
        content));
    layout->addWidget(buildServicesBox());
    layout->addWidget(buildDnsBox());
    layout->addStretch();
}

void TweaksPage::buildTweaks()
{
    const QString init = m_ctx.services.initKey();
    const QStringList keys = m_ctx.distro.lookupKeys();

    for (const TweakDef &def : tweakDefinitions()) {
        if (def.user && !m_ctx.services.supportsUserServices())
            continue;
        QString service;
        for (const QString &k : keys) {
            service = def.services.value(init + QLatin1Char(':') + k);
            if (!service.isEmpty())
                break;
        }
        if (service.isEmpty())
            service = def.services.value(init);
        if (service.isEmpty())
            continue; // not applicable to this init system

        Tweak t;
        t.id = QLatin1String(def.id);
        t.title = tr(def.title);
        t.description = tr(def.description);
        t.service = service;
        t.user = def.user;
        for (const QString &k : keys) {
            if (def.packages.contains(k)) {
                t.packages = def.packages.value(k);
                break;
            }
        }
        m_tweaks << t;
    }
}

QWidget *TweaksPage::buildServicesBox()
{
    auto *box = new QGroupBox(tr("Services"), this);
    auto *grid = new QGridLayout(box);
    grid->setColumnStretch(0, 1);
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(12);

    if (m_tweaks.isEmpty()) {
        grid->addWidget(Ui::mutedLabel(tr("No supported init system was detected."), box), 0, 0, 1, 3);
        return box;
    }

    int row = 0;
    for (Tweak &t : m_tweaks) {
        if (row > 0)
            grid->addWidget(Ui::separator(box), row++, 0, 1, 3);

        auto *texts = new QVBoxLayout;
        texts->setSpacing(2);
        auto *title = new QLabel(t.title, box);
        QFont f = title->font();
        f.setBold(true);
        title->setFont(f);
        title->setToolTip(t.service);
        texts->addWidget(title);
        texts->addWidget(Ui::mutedLabel(t.description, box));

        t.state = new QLabel(box);
        Ui::setRole(t.state, "badge");
        t.check = new QCheckBox(box);
        Ui::setRole(t.check, "switch");
        t.check->setCursor(Qt::PointingHandCursor);
        t.check->setToolTip(t.title);

        grid->addLayout(texts, row, 0);
        grid->addWidget(t.state, row, 1, Qt::AlignVCenter | Qt::AlignRight);
        grid->addWidget(t.check, row, 2, Qt::AlignVCenter | Qt::AlignRight);
        ++row;

        const QString id = t.id;
        connect(t.check, &QCheckBox::clicked, this, [this, id](bool checked) {
            for (Tweak &tw : m_tweaks)
                if (tw.id == id)
                    toggle(tw, checked);
        });
    }
    return box;
}

QWidget *TweaksPage::buildDnsBox()
{
    auto *box = new QGroupBox(tr("DNS server"), this);
    auto *layout = new QVBoxLayout(box);
    layout->addWidget(Ui::mutedLabel(
        tr("Choose the DNS server used by your active wired and wireless connections (requires NetworkManager)."), box));
    auto *row = new QHBoxLayout;
    m_dns = new QComboBox(box);
    for (const DnsPreset &p : dnsPresets)
        m_dns->addItem(*p.v4 ? QString::fromLatin1(p.name) : tr(p.name), QString::fromLatin1(p.v4));
    m_dnsApply = new QPushButton(QIcon::fromTheme(QStringLiteral("dialog-ok-apply")), tr("Apply"), box);
    Ui::setRole(m_dnsApply, "primary");
    m_dnsState = new QLabel(box);
    row->addWidget(m_dns, 1);
    row->addWidget(m_dnsApply);
    layout->addLayout(row);
    layout->addWidget(m_dnsState);

    const bool hasNm = Shell::commandExists(QStringLiteral("nmcli"));
    m_dns->setEnabled(hasNm);
    m_dnsApply->setEnabled(hasNm);
    if (!hasNm)
        m_dnsState->setText(tr("NetworkManager (nmcli) was not found."));
    connect(m_dnsApply, &QPushButton::clicked, this, &TweaksPage::applyDns);
    return box;
}

void TweaksPage::refresh()
{
    QApplication::setOverrideCursor(Qt::WaitCursor);
    for (Tweak &t : m_tweaks) {
        t.exists = m_ctx.services.exists(t.service, t.user);
        const bool enabled = t.exists && m_ctx.services.isEnabled(t.service, t.user);
        const QSignalBlocker block(t.check);
        t.check->setChecked(enabled);
        if (t.exists) {
            t.check->setEnabled(true);
            t.state->setText(enabled ? tr("Enabled") : tr("Disabled"));
        } else if (!t.packages.isEmpty() && m_ctx.pm->supportsNative()) {
            t.check->setEnabled(true);
            t.state->setText(tr("Not installed"));
            t.state->setToolTip(tr("Will be installed when enabled: %1").arg(t.packages.join(QStringLiteral(", "))));
        } else {
            t.check->setEnabled(false);
            t.state->setText(tr("Not available"));
        }
    }

    if (m_dns->isEnabled()) {
        const QString current = activeDns();
        int idx = 0;
        for (int i = 1; i < m_dns->count(); ++i)
            if (!current.isEmpty() && m_dns->itemData(i).toString().startsWith(current.section(QLatin1Char(' '), 0, 0)))
                idx = i;
        m_dns->setCurrentIndex(idx);
        m_dnsState->setText(current.isEmpty() ? tr("Current: automatic") : tr("Current: %1").arg(current));
    }
    QApplication::restoreOverrideCursor();
}

QString TweaksPage::activeDns() const
{
    const QString script = QLatin1String(activeConnectionsScript)
                           + QStringLiteral("\nfor u in $UUIDS; do nmcli -g ipv4.dns connection show \"$u\"; break; done");
    QString out = Shell::run(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), script}).out.trimmed();
    out.replace(QLatin1Char(','), QLatin1Char(' '));
    return out.simplified();
}

void TweaksPage::toggle(Tweak &t, bool enable)
{
    QStringList root;
    if (enable && !t.exists && !t.packages.isEmpty())
        root << m_ctx.pm->installScript(t.packages);

    StepList steps;
    if (t.user) {
        if (!root.isEmpty())
            steps << Step{tr("Installing %1").arg(t.title), root.join(QLatin1Char('\n')), true};
        steps << Step{(enable ? tr("Enabling %1") : tr("Disabling %1")).arg(t.title),
                      QStringLiteral("systemctl --user daemon-reload\n") + m_ctx.services.toggleScript(t.service, enable, true),
                      false};
    } else {
        if (enable && t.service == QLatin1String("ufw")) {
            root << m_ctx.services.toggleScript(t.service, true) << QStringLiteral("ufw --force enable");
        } else if (!enable && t.service == QLatin1String("ufw")) {
            root << QStringLiteral("ufw disable || true") << m_ctx.services.toggleScript(t.service, false);
        } else {
            root << m_ctx.services.toggleScript(t.service, enable);
        }
        steps << Step{(enable ? tr("Enabling %1") : tr("Disabling %1")).arg(t.title), root.join(QLatin1Char('\n')), true};
    }

    RunDialog::run(this, enable ? tr("Enable %1").arg(t.title) : tr("Disable %1").arg(t.title), steps);
    refresh();
}

void TweaksPage::applyDns()
{
    const QString servers = m_dns->currentData().toString();
    QString v6;
    for (const DnsPreset &p : dnsPresets)
        if (servers == QLatin1String(p.v4))
            v6 = QString::fromLatin1(p.v6);
    const QString ignore = servers.isEmpty() ? QStringLiteral("no") : QStringLiteral("yes");

    const QString script =
        QLatin1String(activeConnectionsScript) + QLatin1Char('\n')
        + QStringLiteral("if [ -z \"$UUIDS\" ]; then ") + Shell::echo(tr("No active wired or wireless connection found."))
        + QStringLiteral("; exit 1; fi\n")
        + QStringLiteral("for u in $UUIDS; do\n"
                         "  nmcli connection modify \"$u\" ipv4.dns %1 ipv4.ignore-auto-dns %3 ipv6.dns %2 ipv6.ignore-auto-dns %3\n"
                         "  nmcli connection up \"$u\"\n"
                         "done")
              .arg(Shell::quote(servers), Shell::quote(v6), ignore);

    RunDialog::run(this, tr("Change DNS server"), {Step{tr("Applying DNS settings"), script, true}});
    refresh();
}
