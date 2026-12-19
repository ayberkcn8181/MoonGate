#include "appspage.h"
#include "core/appcontext.h"
#include "rundialog.h"
#include "widgets.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QThread>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <memory>

namespace {

enum Column { ColName, ColDescription, ColSource, ColStatus };
enum Role { RoleAppId = Qt::UserRole + 1, RoleInstalled };

}

AppsPage::AppsPage(AppContext &ctx, QWidget *parent)
    : QWidget(parent)
    , m_ctx(ctx)
    , m_catalog(AppCatalog::load(ctx.language))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(10);
    layout->addWidget(Ui::titleLabel(tr("Install apps"), this));
    layout->addWidget(Ui::mutedLabel(
        tr("Check the applications you want and press Apply. Unchecking an installed application removes it. "
           "Native packages are used when your distribution provides them, Flatpak (Flathub) otherwise."),
        this));

    auto *top = new QHBoxLayout;
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Search applications…"));
    m_search->setClearButtonEnabled(true);
    m_search->addAction(Ui::themeIcon({QStringLiteral("search"), QStringLiteral("edit-find")}), QLineEdit::LeadingPosition);
    m_preferFlatpak = new QCheckBox(tr("Prefer Flatpak"), this);
    Ui::setRole(m_preferFlatpak, "switch");
    m_preferFlatpak->setToolTip(tr("Install from Flathub even when a native package exists."));
    m_preferFlatpak->setChecked(QSettings().value(QStringLiteral("preferFlatpak"), !ctx.pm->supportsNative()).toBool());
    if (!ctx.pm->supportsNative()) {
        m_preferFlatpak->setChecked(true);
        m_preferFlatpak->setEnabled(false);
    }
    top->addWidget(m_search, 1);
    top->addWidget(m_preferFlatpak);
    layout->addLayout(top);

    m_tree = new QTreeWidget(this);
    m_tree->setHeaderLabels({tr("Application"), tr("Description"), tr("Source"), tr("Status")});
    m_tree->setRootIsDecorated(true);
    m_tree->setUniformRowHeights(true);
    m_tree->setIconSize(QSize(24, 24));
    m_tree->setAlternatingRowColors(true);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(ColName, QHeaderView::ResizeToContents);
    m_tree->header()->setSectionResizeMode(ColDescription, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(ColSource, QHeaderView::ResizeToContents);
    m_tree->header()->setSectionResizeMode(ColStatus, QHeaderView::ResizeToContents);
    layout->addWidget(m_tree, 1);

    auto *bottom = new QHBoxLayout;
    m_status = new QLabel(this);
    m_reload = new QPushButton(QIcon::fromTheme(QStringLiteral("view-refresh")), tr("Reload"), this);
    m_reset = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-undo")), tr("Reset"), this);
    m_apply = new QPushButton(QIcon::fromTheme(QStringLiteral("dialog-ok-apply")), tr("Apply"), this);
    Ui::setRole(m_apply, "primary");
    bottom->addWidget(m_status, 1);
    bottom->addWidget(m_reload);
    bottom->addWidget(m_reset);
    bottom->addWidget(m_apply);
    layout->addLayout(bottom);

    connect(m_search, &QLineEdit::textChanged, this, &AppsPage::applyFilter);
    connect(m_preferFlatpak, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("preferFlatpak"), on);
        updateSources();
    });
    connect(m_tree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem *, int col) {
        if (col == ColName)
            updateButtons();
    });
    connect(m_reload, &QPushButton::clicked, this, &AppsPage::refreshInstalled);
    connect(m_reset, &QPushButton::clicked, this, &AppsPage::reset);
    connect(m_apply, &QPushButton::clicked, this, &AppsPage::apply);

    populate();
}

void AppsPage::activate()
{
    if (!m_loaded && !m_loading)
        refreshInstalled();
}

void AppsPage::setSearchText(const QString &text)
{
    m_search->setText(text);
}

void AppsPage::refreshInstalled()
{
    if (m_loading)
        return;
    m_loading = true;
    m_tree->setEnabled(false);
    m_apply->setEnabled(false);
    m_reset->setEnabled(false);
    m_reload->setEnabled(false);
    m_status->setText(tr("Checking installed packages…"));

    auto result = std::make_shared<Installer::InstalledState>();
    const AppContext *ctx = &m_ctx;
    QThread *thread = QThread::create([result, ctx] { *result = Installer::queryInstalledState(*ctx); });
    connect(thread, &QThread::finished, this, [this, result, thread] {
        thread->deleteLater();
        m_state = *result;
        m_loading = false;
        m_loaded = true;
        m_tree->setEnabled(true);
        m_reload->setEnabled(true);
        populate();
    });
    thread->start();
}

QString AppsPage::sourceText(Installer::Source s) const
{
    switch (s) {
    case Installer::Source::Native: return tr("Native (%1)").arg(m_ctx.pm->name());
    case Installer::Source::Flatpak: return tr("Flatpak");
    case Installer::Source::None: break;
    }
    return tr("Not available");
}

void AppsPage::populate()
{
    const QSignalBlocker block(m_tree);
    m_tree->clear();
    const bool prefer = m_preferFlatpak->isChecked();

    for (const AppCategory &cat : m_catalog.categories()) {
        auto *catItem = new QTreeWidgetItem(m_tree);
        catItem->setText(ColName, cat.name);
        catItem->setIcon(ColName, Ui::themeIcon({cat.icon}));
        QFont f = catItem->font(ColName);
        f.setBold(true);
        catItem->setFont(ColName, f);
        catItem->setFlags(Qt::ItemIsEnabled);
        catItem->setFirstColumnSpanned(false);

        for (const AppEntry &app : cat.apps) {
            auto *item = new QTreeWidgetItem(catItem);
            item->setData(ColName, RoleAppId, app.id);
            item->setText(ColName, app.name);
            item->setIcon(ColName, Ui::themeIcon({app.icon, app.flatpak, cat.icon, QStringLiteral("application-x-executable")}));
            item->setText(ColDescription, app.description);
            item->setToolTip(ColDescription, app.description);

            const Installer::Source installed = Installer::installedSource(m_ctx, app, m_state);
            const Installer::Source source =
                installed != Installer::Source::None ? installed : Installer::installSource(m_ctx, app, prefer);
            item->setData(ColName, RoleInstalled, installed != Installer::Source::None);
            item->setText(ColSource, sourceText(source));

            Qt::ItemFlags flags = Qt::ItemIsUserCheckable | Qt::ItemIsSelectable;
            if (m_loaded && (installed != Installer::Source::None || source != Installer::Source::None))
                flags |= Qt::ItemIsEnabled;
            item->setFlags(flags);
            item->setCheckState(ColName, installed != Installer::Source::None ? Qt::Checked : Qt::Unchecked);
            if (installed != Installer::Source::None)
                item->setText(ColStatus, tr("Installed"));
        }
    }
    m_tree->expandAll();
    applyFilter(m_search->text());
    updateButtons();
}

void AppsPage::updateSources()
{
    const bool prefer = m_preferFlatpak->isChecked();
    for (int c = 0; c < m_tree->topLevelItemCount(); ++c) {
        QTreeWidgetItem *cat = m_tree->topLevelItem(c);
        for (int i = 0; i < cat->childCount(); ++i) {
            QTreeWidgetItem *item = cat->child(i);
            if (item->data(ColName, RoleInstalled).toBool())
                continue;
            if (const AppEntry *app = m_catalog.find(item->data(ColName, RoleAppId).toString()))
                item->setText(ColSource, sourceText(Installer::installSource(m_ctx, *app, prefer)));
        }
    }
}

void AppsPage::applyFilter(const QString &text)
{
    const QString needle = text.trimmed();
    for (int c = 0; c < m_tree->topLevelItemCount(); ++c) {
        QTreeWidgetItem *cat = m_tree->topLevelItem(c);
        int visible = 0;
        for (int i = 0; i < cat->childCount(); ++i) {
            QTreeWidgetItem *item = cat->child(i);
            const bool match = needle.isEmpty() || item->text(ColName).contains(needle, Qt::CaseInsensitive)
                               || item->text(ColDescription).contains(needle, Qt::CaseInsensitive);
            item->setHidden(!match);
            visible += match ? 1 : 0;
        }
        cat->setHidden(visible == 0);
    }
}

void AppsPage::updateButtons()
{
    int install = 0, remove = 0;
    for (int c = 0; c < m_tree->topLevelItemCount(); ++c) {
        QTreeWidgetItem *cat = m_tree->topLevelItem(c);
        for (int i = 0; i < cat->childCount(); ++i) {
            QTreeWidgetItem *item = cat->child(i);
            const bool installed = item->data(ColName, RoleInstalled).toBool();
            const bool checked = item->checkState(ColName) == Qt::Checked;
            if (checked && !installed) {
                ++install;
                item->setText(ColStatus, tr("Will be installed"));
            } else if (!checked && installed) {
                ++remove;
                item->setText(ColStatus, tr("Will be removed"));
            } else {
                item->setText(ColStatus, installed ? tr("Installed") : QString());
            }
        }
    }
    const bool dirty = install + remove > 0;
    m_apply->setEnabled(m_loaded && dirty);
    m_reset->setEnabled(m_loaded && dirty);
    if (!m_loaded)
        return;
    if (dirty)
        m_status->setText(tr("%1 to install, %2 to remove").arg(install).arg(remove));
    else
        m_status->setText(tr("No pending changes"));
}

void AppsPage::reset()
{
    populate();
}

void AppsPage::apply()
{
    QList<const AppEntry *> install, remove;
    QStringList installNames, removeNames;
    for (int c = 0; c < m_tree->topLevelItemCount(); ++c) {
        QTreeWidgetItem *cat = m_tree->topLevelItem(c);
        for (int i = 0; i < cat->childCount(); ++i) {
            QTreeWidgetItem *item = cat->child(i);
            const AppEntry *app = m_catalog.find(item->data(ColName, RoleAppId).toString());
            if (!app)
                continue;
            const bool installed = item->data(ColName, RoleInstalled).toBool();
            const bool checked = item->checkState(ColName) == Qt::Checked;
            if (checked && !installed) {
                install << app;
                installNames << app->name;
            } else if (!checked && installed) {
                remove << app;
                removeNames << app->name;
            }
        }
    }
    if (install.isEmpty() && remove.isEmpty())
        return;

    QString summary;
    if (!installNames.isEmpty())
        summary += tr("Install: %1").arg(installNames.join(QStringLiteral(", "))) + QStringLiteral("\n\n");
    if (!removeNames.isEmpty())
        summary += tr("Remove: %1").arg(removeNames.join(QStringLiteral(", "))) + QStringLiteral("\n\n");
    if (m_ctx.pm->needsReboot())
        summary += tr("Native package changes take effect after a reboot.") + QStringLiteral("\n\n");
    summary += tr("Continue?");
    if (QMessageBox::question(this, tr("Apply changes"), summary) != QMessageBox::Yes)
        return;

    QStringList skipped;
    const StepList steps = Installer::buildSteps(m_ctx, install, remove, m_state, m_preferFlatpak->isChecked(), &skipped);
    if (!skipped.isEmpty())
        QMessageBox::information(this, tr("Apply changes"),
                                 tr("These applications are not available for your system and will be skipped: %1")
                                     .arg(skipped.join(QStringLiteral(", "))));
    RunDialog::run(this, tr("Applying changes"), steps);
    refreshInstalled();
}
