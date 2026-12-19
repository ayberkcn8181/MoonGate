#include "rundialog.h"
#include "widgets.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QVBoxLayout>

#include <unistd.h>

RunDialog::RunDialog(const QString &title, StepList steps, QWidget *parent)
    : QDialog(parent)
    , m_steps(std::move(steps))
{
    setWindowTitle(title);
    resize(780, 500);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    auto *body = new QWidget(this);
    auto *layout = new QVBoxLayout(body);
    layout->setContentsMargins(20, 18, 20, 14);
    layout->setSpacing(10);
    outer->addWidget(body, 1);
    layout->addWidget(Ui::titleLabel(title, this));

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 0);
    m_progress->setTextVisible(false);
    layout->addWidget(m_progress);

    m_log = new QPlainTextEdit(this);
    m_log->setObjectName(QStringLiteral("log"));
    m_log->setReadOnly(true);
    m_log->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_log->setMaximumBlockCount(20000);
    m_log->setLineWrapMode(QPlainTextEdit::NoWrap);
    layout->addWidget(m_log, 1);

    auto *footer = new QWidget(this);
    footer->setObjectName(QStringLiteral("dialogFooter"));
    footer->setAttribute(Qt::WA_StyledBackground);
    auto *buttons = new QHBoxLayout(footer);
    buttons->setContentsMargins(20, 10, 20, 10);
    m_copy = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-copy")), tr("Copy output"), this);
    connect(m_copy, &QPushButton::clicked, this,
            [this] { QApplication::clipboard()->setText(m_log->toPlainText()); });
    m_close = new QPushButton(QIcon::fromTheme(QStringLiteral("window-close")), tr("Close"), this);
    m_close->setEnabled(false);
    Ui::setRole(m_close, "primary");
    connect(m_close, &QPushButton::clicked, this, &QDialog::accept);
    buttons->addWidget(m_copy);
    buttons->addStretch();
    buttons->addWidget(m_close);
    outer->addWidget(footer);

    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    connect(m_process, &QProcess::readyRead, this, &RunDialog::onOutput);
    connect(m_process, &QProcess::finished, this, &RunDialog::onFinished);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart)
            finish(false, tr("Could not start the command. Is pkexec (polkit) installed?"));
    });
}

bool RunDialog::run(QWidget *parent, const QString &title, const StepList &steps)
{
    if (steps.isEmpty())
        return true;
    RunDialog dlg(title, steps, parent);
    QMetaObject::invokeMethod(&dlg, &RunDialog::startNext, Qt::QueuedConnection);
    dlg.exec();
    return dlg.succeeded();
}

void RunDialog::startNext()
{
    ++m_index;
    if (m_index >= m_steps.size()) {
        finish(true, tr("Completed successfully."));
        return;
    }

    const Step &step = m_steps.at(m_index);
    m_running = true;
    m_status->setText(tr("Step %1 of %2: %3").arg(m_index + 1).arg(m_steps.size()).arg(step.title));
    appendText(QStringLiteral("\n==> %1\n").arg(step.title));

    const QString script = QStringLiteral("set -e\n") + step.script;
    QString program = QStringLiteral("/bin/sh");
    QStringList args = {QStringLiteral("-c"), script};
    if (step.root && geteuid() != 0) {
        program = QStringLiteral("pkexec");
        args.prepend(QStringLiteral("/bin/sh"));
    }
    m_process->start(program, args);
}

void RunDialog::onOutput()
{
    QString chunk = QString::fromUtf8(m_process->readAll());
    static const QRegularExpression ansi(QStringLiteral("\x1b\\[[0-9;?]*[A-Za-z]"));
    chunk.remove(ansi);
    // Collapse carriage-return progress updates to their final state.
    QStringList lines = chunk.split(QLatin1Char('\n'));
    for (QString &line : lines) {
        while (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
        const int cr = line.lastIndexOf(QLatin1Char('\r'));
        if (cr >= 0)
            line = line.mid(cr + 1);
    }
    appendText(lines.join(QLatin1Char('\n')));
}

void RunDialog::onFinished(int exitCode, QProcess::ExitStatus status)
{
    m_running = false;
    onOutput();
    const Step &step = m_steps.at(m_index);
    if (status != QProcess::NormalExit) {
        finish(false, tr("The command crashed."));
    } else if (step.root && geteuid() != 0 && (exitCode == 126 || exitCode == 127)) {
        finish(false, tr("Authorization was cancelled or denied."));
    } else if (exitCode != 0) {
        finish(false, tr("Failed with exit code %1.").arg(exitCode));
    } else {
        startNext();
    }
}

void RunDialog::finish(bool success, const QString &message)
{
    m_running = false;
    m_success = success;
    m_progress->setRange(0, 1);
    m_progress->setValue(1);
    m_status->setText(QStringLiteral("<b>%1</b>").arg(message.toHtmlEscaped()));
    appendText(QStringLiteral("\n==> %1\n").arg(message));
    m_close->setEnabled(true);
    m_close->setDefault(true);
    m_close->setFocus();
}

void RunDialog::appendText(const QString &text)
{
    if (text.isEmpty())
        return;
    QScrollBar *bar = m_log->verticalScrollBar();
    const bool atBottom = bar->value() >= bar->maximum() - 4;
    m_log->moveCursor(QTextCursor::End);
    m_log->insertPlainText(text);
    if (atBottom)
        bar->setValue(bar->maximum());
}

void RunDialog::closeEvent(QCloseEvent *event)
{
    if (m_running)
        event->ignore();
    else
        QDialog::closeEvent(event);
}

void RunDialog::reject()
{
    if (!m_running)
        QDialog::reject();
}
