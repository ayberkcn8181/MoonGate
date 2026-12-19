#pragma once

#include "core/appcatalog.h"
#include "core/installer.h"

#include <QWidget>

struct AppContext;
class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

// Package installer: pick applications from a curated, cross-distro catalog.
// Checked = should be installed; unchecking an installed app removes it.
class AppsPage : public QWidget
{
    Q_OBJECT
public:
    explicit AppsPage(AppContext &ctx, QWidget *parent = nullptr);

    // Called when the page becomes visible; loads the installed state once.
    void activate();
    void setSearchText(const QString &text);

private:
    void refreshInstalled();
    void populate();
    void updateSources();
    void updateButtons();
    void applyFilter(const QString &text);
    void apply();
    void reset();
    QString sourceText(Installer::Source s) const;

    AppContext &m_ctx;
    AppCatalog m_catalog;
    Installer::InstalledState m_state;
    bool m_loaded = false;
    bool m_loading = false;

    QLineEdit *m_search = nullptr;
    QCheckBox *m_preferFlatpak = nullptr;
    QTreeWidget *m_tree = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_apply = nullptr;
    QPushButton *m_reset = nullptr;
    QPushButton *m_reload = nullptr;
};
