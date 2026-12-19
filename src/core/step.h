#pragma once

#include <QList>
#include <QString>

// One unit of work executed by RunDialog: a POSIX shell script that is run
// either as the current user or as root (through pkexec).
struct Step {
    QString title;
    QString script;
    bool root = true;
};

using StepList = QList<Step>;
