#include "shell.h"

#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

namespace Shell {

QString quote(const QString &s)
{
    if (s.isEmpty())
        return QStringLiteral("''");
    static const QRegularExpression safe(QStringLiteral("^[A-Za-z0-9_@%+=:,./-]+$"));
    if (safe.match(s).hasMatch())
        return s;
    QString r = s;
    r.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
    return QLatin1Char('\'') + r + QLatin1Char('\'');
}

QString quoteList(const QStringList &list)
{
    QStringList quoted;
    quoted.reserve(list.size());
    for (const QString &s : list)
        quoted << quote(s);
    return quoted.join(QLatin1Char(' '));
}

QString echo(const QString &message)
{
    return QStringLiteral("echo ") + quote(message);
}

bool commandExists(const QString &command)
{
    if (!QStandardPaths::findExecutable(command).isEmpty())
        return true;
    static const QStringList extra = {QStringLiteral("/usr/local/sbin"), QStringLiteral("/usr/sbin"),
                                      QStringLiteral("/sbin")};
    return !QStandardPaths::findExecutable(command, extra).isEmpty();
}

Result run(const QString &program, const QStringList &args, int timeoutMs)
{
    Result r;
    QProcess p;
    p.setProcessChannelMode(QProcess::SeparateChannels);
    p.start(program, args);
    if (!p.waitForStarted(3000))
        return r;
    if (!p.waitForFinished(timeoutMs)) {
        p.kill();
        p.waitForFinished(1000);
        return r;
    }
    r.exitCode = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    r.out = QString::fromUtf8(p.readAllStandardOutput());
    return r;
}

QString readFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.readAll());
}

}
