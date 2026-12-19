#include "homepage.h"
#include "appinfo.h"
#include "core/appcontext.h"
#include "core/autostart.h"
#include "mainwindow.h"
#include "widgets.h"

#include <QCheckBox>
#include <QDesktopServices>
#include <QFile>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

namespace {

QPushButton *tileButton(const QIcon &icon, const QString &text, QWidget *parent)
{
    QString label = text;
    label.replace(QLatin1Char('&'), QStringLiteral("&&")); // not a mnemonic
    auto *b = new QPushButton(icon, QStringLiteral("  ") + label, parent);
    Ui::setRole(b, "tile");
    b->setIconSize(QSize(28, 28));
    b->setMinimumHeight(60);
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

}

HomePage::HomePage(AppContext &ctx, QWidget *parent)
    : QWidget(parent)
    , m_ctx(ctx)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto *page = new QWidget(this);
    QWidget *content = Ui::scrollPage(page);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(18);
    layout->addWidget(buildHero());
    layout->addWidget(buildLinks());
    layout->addWidget(buildActions());
    layout->addStretch(1);

    outer->addWidget(page, 1);
    outer->addWidget(buildFooter());
}

QWidget *HomePage::buildHero()
{
    auto *hero = new QFrame(this);
    hero->setObjectName(QStringLiteral("hero"));
    auto *row = new QHBoxLayout(hero);
    row->setContentsMargins(24, 22, 24, 22);
    row->setSpacing(22);

    auto *logo = new QLabel(hero);
    const QIcon distroIcon = Ui::themeIcon({m_ctx.distro.logo, m_ctx.distro.id + QStringLiteral("-logo"),
                                            QStringLiteral("distributor-logo-") + m_ctx.distro.id,
                                            QStringLiteral("distributor-logo")});
    logo->setPixmap(distroIcon.pixmap(88, 88));
    logo->setFixedSize(96, 96);
    logo->setAlignment(Qt::AlignCenter);
    row->addWidget(logo, 0, Qt::AlignTop);

    auto *texts = new QVBoxLayout;
    texts->setSpacing(8);
    texts->addWidget(Ui::titleLabel(tr("Welcome to %1!").arg(m_ctx.distro.prettyName), hero));
    auto *intro = new QLabel(
        tr("This assistant helps you set up and maintain your system: install popular applications, "
           "toggle useful services, fix common problems and keep everything up to date. "
           "It adapts automatically to your distribution."),
        hero);
    intro->setWordWrap(true);
    texts->addWidget(intro);

    auto *badges = new QHBoxLayout;
    badges->setSpacing(6);
    auto badge = [&](const QString &text) {
        auto *b = new QLabel(text, hero);
        Ui::setRole(b, "badge");
        badges->addWidget(b);
    };
    badge(m_ctx.pm->name());
    badge(m_ctx.services.initName());
    badge(m_ctx.distro.familyKey());
    if (m_ctx.distro.immutable)
        badge(tr("immutable"));
    badges->addStretch();
    texts->addLayout(badges);

    QString note;
    if (m_ctx.pm->needsReboot())
        note = tr("Immutable system detected: package changes apply after a reboot.");
    else if (!m_ctx.pm->supportsNative())
        note = tr("Native packages are not managed on this system; Flatpak is used instead.");
    if (!note.isEmpty())
        texts->addWidget(Ui::mutedLabel(note, hero));
    row->addLayout(texts, 1);
    return hero;
}

QList<HomePage::Link> HomePage::collectLinks() const
{
    QList<Link> links;
    auto add = [&links](const QString &type, const QString &url) {
        if (url.isEmpty())
            return;
        for (const Link &l : links)
            if (l.type == type || l.url == url)
                return;
        links << Link{type, url};
    };

    // Curated links for well known distributions.
    QFile f(QStringLiteral(":/distros.json"));
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
        // Only the distro itself, not its parents: Ubuntu users should not get Debian's forum.
        if (root.contains(m_ctx.distro.id)) {
            for (const QJsonValue &v : root.value(m_ctx.distro.id).toArray()) {
                const QJsonObject o = v.toObject();
                add(o.value(QStringLiteral("type")).toString(), o.value(QStringLiteral("url")).toString());
            }
        }
    }
    // Whatever the distro declares in os-release.
    add(QStringLiteral("website"), m_ctx.distro.homeUrl);
    add(QStringLiteral("docs"), m_ctx.distro.documentationUrl);
    add(QStringLiteral("support"), m_ctx.distro.supportUrl);
    add(QStringLiteral("bugs"), m_ctx.distro.bugReportUrl);
    // Generic, distro independent resources.
    add(QStringLiteral("flathub"), QStringLiteral("https://flathub.org"));
    add(QStringLiteral("archwiki"), QStringLiteral("https://wiki.archlinux.org"));
    return links;
}

QString HomePage::linkLabel(const QString &type) const
{
    if (type == QLatin1String("website")) return tr("Website");
    if (type == QLatin1String("docs")) return tr("Documentation");
    if (type == QLatin1String("wiki")) return tr("Wiki");
    if (type == QLatin1String("news")) return tr("News");
    if (type == QLatin1String("forum")) return tr("Forum");
    if (type == QLatin1String("support")) return tr("Support");
    if (type == QLatin1String("chat")) return tr("Chat");
    if (type == QLatin1String("bugs")) return tr("Report a bug");
    if (type == QLatin1String("source")) return tr("Source code");
    if (type == QLatin1String("donate")) return tr("Donate");
    if (type == QLatin1String("flathub")) return tr("Flathub");
    if (type == QLatin1String("archwiki")) return tr("ArchWiki (general Linux help)");
    return type;
}

QWidget *HomePage::buildLinks()
{
    struct Section {
        QString title;
        QStringList types;
    };
    const QList<Section> sections = {
        {tr("Documentation"), {QStringLiteral("website"), QStringLiteral("docs"), QStringLiteral("wiki"), QStringLiteral("news")}},
        {tr("Support"), {QStringLiteral("forum"), QStringLiteral("support"), QStringLiteral("chat"), QStringLiteral("bugs")}},
        {tr("Resources"), {QStringLiteral("source"), QStringLiteral("donate"), QStringLiteral("flathub"), QStringLiteral("archwiki")}},
    };
    auto iconFor = [](const QString &type) -> QStringList {
        if (type == QLatin1String("website")) return {QStringLiteral("internet-web-browser"), QStringLiteral("applications-internet")};
        if (type == QLatin1String("docs") || type == QLatin1String("wiki")) return {QStringLiteral("help-contents"), QStringLiteral("documentation")};
        if (type == QLatin1String("news")) return {QStringLiteral("news-subscribe"), QStringLiteral("application-rss+xml")};
        if (type == QLatin1String("forum") || type == QLatin1String("chat")) return {QStringLiteral("dialog-messages"), QStringLiteral("internet-chat")};
        if (type == QLatin1String("support")) return {QStringLiteral("help-browser"), QStringLiteral("system-help")};
        if (type == QLatin1String("bugs")) return {QStringLiteral("tools-report-bug"), QStringLiteral("dialog-warning")};
        if (type == QLatin1String("source")) return {QStringLiteral("text-x-script"), QStringLiteral("code-context")};
        if (type == QLatin1String("donate")) return {QStringLiteral("emblem-favorite"), QStringLiteral("love")};
        if (type == QLatin1String("flathub")) return {QStringLiteral("flatpak-discover"), QStringLiteral("package-x-generic")};
        return {QStringLiteral("help-about"), QStringLiteral("applications-internet")};
    };

    const QList<Link> links = collectLinks();
    auto *box = new QWidget(this);
    auto *grid = new QGridLayout(box);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(2);

    int col = 0;
    for (const Section &s : sections) {
        int row = 0;
        auto *label = Ui::sectionLabel(s.title, box);
        label->setContentsMargins(10, 0, 0, 4);
        grid->addWidget(label, row++, col);
        for (const QString &type : s.types) {
            for (const Link &l : links) {
                if (l.type != type)
                    continue;
                auto *b = new QPushButton(Ui::themeIcon(iconFor(type)), linkLabel(type), box);
                Ui::setRole(b, "link");
                b->setToolTip(l.url);
                b->setCursor(Qt::PointingHandCursor);
                const QUrl url(l.url);
                connect(b, &QPushButton::clicked, this, [url] { QDesktopServices::openUrl(url); });
                grid->addWidget(b, row++, col);
            }
        }
        grid->setRowStretch(row, 1);
        grid->setColumnStretch(col, 1);
        ++col;
    }
    return box;
}

QWidget *HomePage::buildActions()
{
    auto *box = new QWidget(this);
    auto *layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    auto *label = Ui::sectionLabel(tr("Get started"), box);
    label->setContentsMargins(10, 0, 0, 0);
    layout->addWidget(label);

    auto *grid = new QGridLayout;
    grid->setSpacing(12);

    auto *apps = tileButton(Ui::themeIcon({QStringLiteral("system-software-install"), QStringLiteral("plasmadiscover")}),
                            tr("Install apps"), box);
    auto *tweaks = tileButton(Ui::themeIcon({QStringLiteral("preferences-system"), QStringLiteral("configure")}),
                              tr("Tweaks"), box);
    auto *fixes = tileButton(Ui::themeIcon({QStringLiteral("tools-wizard"), QStringLiteral("applications-utilities")}),
                             tr("Fixes & maintenance"), box);
    auto *update = tileButton(Ui::themeIcon({QStringLiteral("system-software-update"), QStringLiteral("update-none")}),
                              tr("Update system"), box);
    auto *info = tileButton(Ui::themeIcon({QStringLiteral("computer"), QStringLiteral("dialog-information")}),
                            tr("System info"), box);
    auto *about = tileButton(Ui::themeIcon({QStringLiteral("help-about"), QStringLiteral("dialog-information")}),
                             tr("About"), box);

    grid->addWidget(apps, 0, 0);
    grid->addWidget(tweaks, 0, 1);
    grid->addWidget(fixes, 0, 2);
    grid->addWidget(update, 1, 0);
    grid->addWidget(info, 1, 1);
    grid->addWidget(about, 1, 2);
    layout->addLayout(grid);

    connect(apps, &QPushButton::clicked, this, [this] { Q_EMIT navigate(MainWindow::Apps); });
    connect(tweaks, &QPushButton::clicked, this, [this] { Q_EMIT navigate(MainWindow::Tweaks); });
    connect(fixes, &QPushButton::clicked, this, [this] { Q_EMIT navigate(MainWindow::Fixes); });
    connect(info, &QPushButton::clicked, this, [this] { Q_EMIT navigate(MainWindow::SysInfo); });
    connect(update, &QPushButton::clicked, this, &HomePage::updateRequested);
    connect(about, &QPushButton::clicked, this, &HomePage::aboutRequested);
    return box;
}

QWidget *HomePage::buildFooter()
{
    auto *bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("footer"));
    bar->setAttribute(Qt::WA_StyledBackground);
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(28, 10, 28, 10);

    auto *autostart = new QCheckBox(tr("Launch at start"), bar);
    Ui::setRole(autostart, "switch");
    autostart->setChecked(Autostart::isEnabled());
    connect(autostart, &QCheckBox::toggled, this, [this, autostart](bool on) {
        if (!Autostart::setEnabled(on)) {
            QMessageBox::warning(this, tr("Launch at start"), tr("Could not update the autostart entry."));
            const QSignalBlocker block(autostart);
            autostart->setChecked(!on);
        }
    });

    auto *settings = new QPushButton(Ui::themeIcon({QStringLiteral("preferences-desktop-theme"), QStringLiteral("configure")}),
                                     tr("Theme and language"), bar);
    Ui::setRole(settings, "link");
    settings->setCursor(Qt::PointingHandCursor);
    connect(settings, &QPushButton::clicked, this, [this] { Q_EMIT navigate(MainWindow::Settings); });

    layout->addWidget(autostart);
    layout->addStretch();
    layout->addWidget(settings);
    return bar;
}
