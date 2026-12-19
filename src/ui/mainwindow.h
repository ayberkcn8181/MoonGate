#pragma once

#include <QMainWindow>

struct AppContext;
class QLabel;
class QLineEdit;
class QListWidget;
class QToolButton;
class QStackedWidget;
class HomePage;
class AppsPage;
class TweaksPage;
class FixesPage;
class SysInfoPage;
class SettingsPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    enum Page { Home, Apps, Tweaks, Fixes, SysInfo, Settings };

    explicit MainWindow(AppContext &ctx, QWidget *parent = nullptr);

    void showPage(Page page);

private:
    void showAbout();
    QWidget *buildVistaChrome(QWidget *parent);
    void onPageChanged(int page);
    void goHistory(int delta);
    void runUpdate();

    AppContext &m_ctx;
    QListWidget *m_nav = nullptr;
    QStackedWidget *m_stack = nullptr;
    HomePage *m_home = nullptr;
    AppsPage *m_apps = nullptr;
    TweaksPage *m_tweaks = nullptr;
    FixesPage *m_fixes = nullptr;
    SysInfoPage *m_sysinfo = nullptr;
    SettingsPage *m_settings = nullptr;
    QListWidget *m_navBottom = nullptr;

    // Explorer-style chrome, only visible with the Windows Vista theme.
    QWidget *m_chrome = nullptr;
    QToolButton *m_back = nullptr;
    QToolButton *m_forward = nullptr;
    QLabel *m_breadcrumb = nullptr;
    QLineEdit *m_search = nullptr;
    QStringList m_pageNames;
    QList<int> m_history;
    int m_historyPos = -1;
    bool m_navigatingHistory = false;
};
