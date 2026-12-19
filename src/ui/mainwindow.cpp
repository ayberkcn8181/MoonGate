#include "mainwindow.h"
#include "appinfo.h"
#include "appspage.h"
#include "core/appcontext.h"
#include "fixespage.h"
#include "homepage.h"
#include "sysinfopage.h"
#include "settingspage.h"
#include "tweakspage.h"
#include "theme.h"
#include "widgets.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QToolButton>
#include <QVBoxLayout>
#include <QListWidget>
#include <QMessageBox>
#include <QStackedWidget>

MainWindow::MainWindow(AppContext &ctx, QWidget *parent)
    : QMainWindow(parent)
    , m_ctx(ctx)
{
    setWindowTitle(QLatin1String(AppInfo::DisplayName));
    setWindowIcon(QIcon(QStringLiteral(":/icons/moongate.svg")));
    resize(1060, 720);

    auto *central = new QWidget(this);
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // ---- sidebar: brand header, navigation, settings at the bottom ----
    auto *sidebar = new QWidget(central);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setAttribute(Qt::WA_StyledBackground);
    sidebar->setFixedWidth(236);
    auto *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(0, 18, 0, 12);
    side->setSpacing(6);

    auto *brand = new QHBoxLayout;
    brand->setContentsMargins(22, 0, 16, 10);
    brand->setSpacing(10);
    auto *logo = new QLabel(sidebar);
    logo->setPixmap(QIcon(QStringLiteral(":/icons/moongate.svg")).pixmap(36, 36));
    auto *names = new QVBoxLayout;
    names->setSpacing(0);
    auto *appName = new QLabel(QLatin1String(AppInfo::DisplayName), sidebar);
    appName->setObjectName(QStringLiteral("appName"));
    auto *tagline = new QLabel(ctx.distro.name, sidebar);
    tagline->setObjectName(QStringLiteral("appTagline"));
    names->addWidget(appName);
    names->addWidget(tagline);
    brand->addWidget(logo);
    brand->addLayout(names, 1);
    side->addLayout(brand);

    auto makeNav = [sidebar] {
        auto *nav = new QListWidget(sidebar);
        nav->setObjectName(QStringLiteral("nav"));
        nav->setIconSize(QSize(20, 20));
        nav->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        nav->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        nav->setCursor(Qt::PointingHandCursor);
        return nav;
    };
    m_nav = makeNav();
    m_navBottom = makeNav();

    auto addNav = [this](QListWidget *nav, const QStringList &icons, const QString &text) {
        m_pageNames << text;
        auto *item = new QListWidgetItem(Ui::themeIcon(icons), text, nav);
        item->setSizeHint(QSize(0, 42));
    };
    addNav(m_nav, {QStringLiteral("go-home"), QStringLiteral("user-home")}, tr("Welcome"));
    addNav(m_nav, {QStringLiteral("system-software-install"), QStringLiteral("plasmadiscover"), QStringLiteral("package-x-generic")},
           tr("Install apps"));
    addNav(m_nav, {QStringLiteral("preferences-system"), QStringLiteral("configure")}, tr("Tweaks"));
    addNav(m_nav, {QStringLiteral("tools-wizard"), QStringLiteral("applications-utilities"), QStringLiteral("tools")},
           tr("Fixes & maintenance"));
    addNav(m_nav, {QStringLiteral("computer"), QStringLiteral("dialog-information")}, tr("System info"));
    addNav(m_navBottom, {QStringLiteral("preferences-desktop-theme"), QStringLiteral("preferences-desktop-color"),
                         QStringLiteral("configure")},
           tr("Settings"));
    m_navBottom->setFixedHeight(66);

    side->addWidget(m_nav, 1);
    side->addWidget(m_navBottom);

    // ---- pages ----
    m_stack = new QStackedWidget(central);
    m_home = new HomePage(ctx, m_stack);
    m_apps = new AppsPage(ctx, m_stack);
    m_tweaks = new TweaksPage(ctx, m_stack);
    m_fixes = new FixesPage(ctx, m_stack);
    m_sysinfo = new SysInfoPage(ctx, m_stack);
    m_settings = new SettingsPage(m_stack);
    m_stack->addWidget(m_home);
    m_stack->addWidget(m_apps);
    m_stack->addWidget(m_tweaks);
    m_stack->addWidget(m_fixes);
    m_stack->addWidget(m_sysinfo);
    m_stack->addWidget(m_settings);

    auto *right = new QVBoxLayout;
    right->setContentsMargins(0, 0, 0, 0);
    right->setSpacing(0);
    m_chrome = buildVistaChrome(central);
    right->addWidget(m_chrome);
    right->addWidget(m_stack, 1);

    layout->addWidget(sidebar);
    layout->addLayout(right, 1);
    setCentralWidget(central);

    connect(m_stack, &QStackedWidget::currentChanged, this, &MainWindow::onPageChanged);
    auto syncChrome = [this] { m_chrome->setVisible(Theme::current().kind == Theme::Kind::Vista); };
    connect(Theme::Notifier::instance(), &Theme::Notifier::changed, this, syncChrome);
    syncChrome();

    // The two lists act as one navigation: selecting in one clears the other.
    connect(m_navBottom, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0)
            return;
        const QSignalBlocker block(m_nav);
        m_nav->clearSelection();
        m_nav->setCurrentRow(-1);
        m_stack->setCurrentIndex(Settings);
    });
    connect(m_nav, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0)
            return;
        {
            const QSignalBlocker block(m_navBottom);
            m_navBottom->clearSelection();
            m_navBottom->setCurrentRow(-1);
        }
        m_stack->setCurrentIndex(row);
        if (row == Apps)
            m_apps->activate();
        else if (row == Tweaks)
            m_tweaks->refresh();
        else if (row == SysInfo)
            m_sysinfo->activate();
    });
    connect(m_home, &HomePage::navigate, this, [this](int page) { showPage(static_cast<Page>(page)); });
    connect(m_home, &HomePage::updateRequested, this, &MainWindow::runUpdate);
    connect(m_home, &HomePage::aboutRequested, this, &MainWindow::showAbout);

    m_nav->setCurrentRow(Home);
    onPageChanged(m_stack->currentIndex());
}

void MainWindow::showPage(Page page)
{
    if (page == Settings)
        m_navBottom->setCurrentRow(0);
    else
        m_nav->setCurrentRow(page);
}

void MainWindow::runUpdate()
{
    showPage(Fixes);
    m_fixes->runAction(QStringLiteral("update"));
}

QWidget *MainWindow::buildVistaChrome(QWidget *parent)
{
    auto *chrome = new QWidget(parent);
    auto *col = new QVBoxLayout(chrome);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(0);

    // Row 1: Aero glass with round back/forward buttons, breadcrumb and search.
    auto *glass = new QFrame(chrome);
    glass->setObjectName(QStringLiteral("glassBar"));
    auto *row = new QHBoxLayout(glass);
    row->setContentsMargins(6, 5, 8, 5);
    row->setSpacing(2);
    auto roundButton = [glass](const QString &name, const QString &objectName, const QString &tip) {
        auto *b = new QToolButton(glass);
        b->setObjectName(objectName);
        QIcon icon;
        icon.addFile(QStringLiteral(":/icons/vista/%1.svg").arg(name), QSize(28, 28), QIcon::Normal);
        icon.addFile(QStringLiteral(":/icons/vista/%1-disabled.svg").arg(name), QSize(28, 28), QIcon::Disabled);
        b->setIcon(icon);
        b->setIconSize(QSize(28, 28));
        b->setToolTip(tip);
        b->setCursor(Qt::PointingHandCursor);
        return b;
    };
    m_back = roundButton(QStringLiteral("back"), QStringLiteral("navBack"), tr("Back"));
    m_forward = roundButton(QStringLiteral("forward"), QStringLiteral("navForward"), tr("Forward"));
    connect(m_back, &QToolButton::clicked, this, [this] { goHistory(-1); });
    connect(m_forward, &QToolButton::clicked, this, [this] { goHistory(1); });

    auto *address = new QFrame(glass);
    address->setObjectName(QStringLiteral("addressBar"));
    auto *addr = new QHBoxLayout(address);
    addr->setContentsMargins(5, 2, 5, 2);
    addr->setSpacing(4);
    auto *addrIcon = new QLabel(address);
    addrIcon->setPixmap(QIcon(QStringLiteral(":/icons/moongate.svg")).pixmap(16, 16));
    m_breadcrumb = new QLabel(address);
    m_breadcrumb->setObjectName(QStringLiteral("breadcrumb"));
    addr->addWidget(addrIcon);
    addr->addWidget(m_breadcrumb, 1);

    m_search = new QLineEdit(glass);
    m_search->setObjectName(QStringLiteral("glassSearch"));
    m_search->setPlaceholderText(tr("Search apps"));
    m_search->setFixedWidth(220);
    m_search->addAction(Ui::themeIcon({QStringLiteral("search"), QStringLiteral("edit-find")}), QLineEdit::TrailingPosition);
    connect(m_search, &QLineEdit::textEdited, this, [this](const QString &text) {
        if (m_stack->currentIndex() != Apps)
            showPage(Apps);
        m_apps->setSearchText(text);
    });

    row->addWidget(m_back);
    row->addWidget(m_forward);
    row->addSpacing(6);
    row->addWidget(address, 1);
    row->addSpacing(6);
    row->addWidget(m_search);

    // Row 2: glossy dark-blue command bar.
    auto *bar = new QFrame(chrome);
    bar->setObjectName(QStringLiteral("commandBar"));
    auto *cmds = new QHBoxLayout(bar);
    cmds->setContentsMargins(6, 2, 6, 2);
    cmds->setSpacing(2);
    auto command = [bar](const QStringList &icons, const QString &text) {
        auto *b = new QToolButton(bar);
        Ui::setRole(b, "command");
        b->setIcon(Ui::themeIcon(icons));
        b->setIconSize(QSize(16, 16));
        QString label = text;
        b->setText(label.replace(QLatin1Char('&'), QStringLiteral("&&")));
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        b->setCursor(Qt::PointingHandCursor);
        return b;
    };
    auto *update = command({QStringLiteral("system-software-update")}, tr("Update system"));
    auto *install = command({QStringLiteral("system-software-install")}, tr("Install apps"));
    auto *fixes = command({QStringLiteral("tools-wizard"), QStringLiteral("applications-utilities")}, tr("Fixes & maintenance"));
    auto *settings = command({QStringLiteral("preferences-desktop-theme"), QStringLiteral("configure")}, tr("Settings"));
    auto *help = command({QStringLiteral("help-about"), QStringLiteral("help-contents")}, QString());
    help->setToolTip(tr("About"));
    help->setToolButtonStyle(Qt::ToolButtonIconOnly);
    connect(update, &QToolButton::clicked, this, &MainWindow::runUpdate);
    connect(install, &QToolButton::clicked, this, [this] { showPage(Apps); });
    connect(fixes, &QToolButton::clicked, this, [this] { showPage(Fixes); });
    connect(settings, &QToolButton::clicked, this, [this] { showPage(Settings); });
    connect(help, &QToolButton::clicked, this, &MainWindow::showAbout);
    cmds->addWidget(update);
    cmds->addWidget(install);
    cmds->addWidget(fixes);
    cmds->addStretch();
    cmds->addWidget(settings);
    cmds->addWidget(help);

    col->addWidget(glass);
    col->addWidget(bar);
    return chrome;
}

void MainWindow::onPageChanged(int page)
{
    if (!m_navigatingHistory) {
        while (m_history.size() > m_historyPos + 1)
            m_history.removeLast();
        if (m_history.isEmpty() || m_history.last() != page)
            m_history << page;
        m_historyPos = m_history.size() - 1;
    }
    m_back->setEnabled(m_historyPos > 0);
    m_forward->setEnabled(m_historyPos >= 0 && m_historyPos < m_history.size() - 1);
    const QString name = page >= 0 && page < m_pageNames.size() ? m_pageNames.at(page) : QString();
    m_breadcrumb->setText(QStringLiteral("%1  \u25B8  %2").arg(QLatin1String(AppInfo::DisplayName), name));
}

void MainWindow::goHistory(int delta)
{
    const int pos = m_historyPos + delta;
    if (pos < 0 || pos >= m_history.size())
        return;
    m_historyPos = pos;
    m_navigatingHistory = true;
    showPage(static_cast<Page>(m_history.at(pos)));
    m_navigatingHistory = false;
}

void MainWindow::showAbout()
{
    QMessageBox box(this);
    box.setWindowTitle(tr("About %1").arg(QLatin1String(AppInfo::DisplayName)));
    box.setIconPixmap(QIcon(QStringLiteral(":/icons/moongate.svg")).pixmap(64, 64));
    box.setTextFormat(Qt::RichText);
    box.setText(QStringLiteral("<h3>%1 %2</h3>").arg(QLatin1String(AppInfo::DisplayName), QLatin1String(AppInfo::Version)));
    box.setInformativeText(
        tr("A distribution-independent welcome and maintenance tool for Linux, inspired by CachyOS Welcome.")
        + QStringLiteral("<br><br>")
        + tr("Detected: %1 · package manager: %2 · init: %3")
              .arg(m_ctx.distro.prettyName.toHtmlEscaped(), m_ctx.pm->name(), m_ctx.services.initName())
        + QStringLiteral("<br>Qt %1").arg(QLatin1String(qVersion())));
    box.exec();
}
