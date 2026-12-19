#pragma once

#include <QWidget>

struct AppContext;
class QTreeWidget;
class QPushButton;

class SysInfoPage : public QWidget
{
    Q_OBJECT
public:
    explicit SysInfoPage(AppContext &ctx, QWidget *parent = nullptr);

    void activate();

private:
    void reload();
    void copy();

    AppContext &m_ctx;
    QTreeWidget *m_tree = nullptr;
    QPushButton *m_reload = nullptr;
    bool m_loaded = false;
    bool m_loading = false;
};
