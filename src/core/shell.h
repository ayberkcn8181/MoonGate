#pragma once

#include <QString>
#include <QStringList>

namespace Shell {

struct Result {
    int exitCode = -1;
    QString out;
    bool ok() const { return exitCode == 0; }
};

// Quote a string so it is safe to paste into a POSIX sh command line.
QString quote(const QString &s);
QString quoteList(const QStringList &list);

// `echo` a (possibly translated) message safely inside a script.
QString echo(const QString &message);

// Looks in $PATH and the usual sbin directories.
bool commandExists(const QString &command);

// Run a program synchronously (unprivileged) and capture stdout.
Result run(const QString &program, const QStringList &args = {}, int timeoutMs = 15000);

QString readFile(const QString &path);

}
