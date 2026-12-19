#include "sysinfopage.h"
#include "core/appcontext.h"
#include "core/systeminfo.h"
#include "widgets.h"

#include <QApplication>
#include <QClipboard>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QThread>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <memory>

SysInfoPage::SysInfoPage(AppContext &ctx, QWidget *parent)
    : QWidget(parent)
    , m_ctx(ctx)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(10);
    layout->addWidget(Ui::titleLabel(tr("System info"), this));
    layout->addWidget(Ui::mutedLabel(tr("A summary of your hardware and software. Handy when asking for help on a forum."), this));

    m_tree = new QTreeWidget(this);
    m_tree->setHeaderHidden(true);
    m_tree->setColumnCount(2);
    m_tree->setRootIsDecorated(false);
    m_tree->setAlternatingRowColors(true);
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tree->header()->setStretchLastSection(true);
    layout->addWidget(m_tree, 1);

    auto *buttons = new QHBoxLayout;
    m_reload = new QPushButton(QIcon::fromTheme(QStringLiteral("view-refresh")), tr("Refresh"), this);
    auto *copyBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-copy")), tr("Copy to clipboard"), this);
    buttons->addStretch();
    buttons->addWidget(m_reload);
    buttons->addWidget(copyBtn);
    layout->addLayout(buttons);

    connect(m_reload, &QPushButton::clicked, this, &SysInfoPage::reload);
    connect(copyBtn, &QPushButton::clicked, this, &SysInfoPage::copy);
}

void SysInfoPage::activate()
{
    if (!m_loaded)
        reload();
}

void SysInfoPage::reload()
{
    if (m_loading)
        return;
    m_loading = true;
    m_reload->setEnabled(false);
    m_tree->clear();
    new QTreeWidgetItem(m_tree, {tr("Loading…")});

    auto result = std::make_shared<QList<SystemInfo::Entry>>();
    const AppContext *ctx = &m_ctx;
    QThread *thread = QThread::create([result, ctx] { *result = SystemInfo::collect(*ctx); });
    connect(thread, &QThread::finished, this, [this, result, thread] {
        thread->deleteLater();
        m_tree->clear();
        for (const auto &e : *result) {
            auto *item = new QTreeWidgetItem(m_tree, {e.first, e.second});
            QFont f = item->font(0);
            f.setBold(true);
            item->setFont(0, f);
        }
        m_loading = false;
        m_loaded = true;
        m_reload->setEnabled(true);
    });
    thread->start();
}

void SysInfoPage::copy()
{
    QStringList lines;
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        const QTreeWidgetItem *item = m_tree->topLevelItem(i);
        lines << item->text(0) + QStringLiteral(": ") + item->text(1);
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
}
