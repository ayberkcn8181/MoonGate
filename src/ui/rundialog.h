#pragma once

#include "core/step.h"

#include <QDialog>
#include <QProcess>

class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;

// Runs a list of steps one after another, streaming their output.
// Root steps are executed through pkexec (polkit asks for the password).
class RunDialog : public QDialog
{
    Q_OBJECT
public:
    RunDialog(const QString &title, StepList steps, QWidget *parent = nullptr);

    bool succeeded() const { return m_success; }

    // Convenience: shows the dialog modally and returns true on success.
    static bool run(QWidget *parent, const QString &title, const StepList &steps);

protected:
    void closeEvent(QCloseEvent *event) override;
    void reject() override;

private:
    void startNext();
    void onOutput();
    void onFinished(int exitCode, QProcess::ExitStatus status);
    void finish(bool success, const QString &message);
    void appendText(const QString &text);

    StepList m_steps;
    int m_index = -1;
    bool m_running = false;
    bool m_success = false;
    QProcess *m_process = nullptr;
    QLabel *m_status = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QProgressBar *m_progress = nullptr;
    QPushButton *m_close = nullptr;
    QPushButton *m_copy = nullptr;
};
