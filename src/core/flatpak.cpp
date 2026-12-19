#include "flatpak.h"
#include "packagemanager.h"
#include "shell.h"

#include <QCoreApplication>

namespace Flatpak {

bool available()
{
    return Shell::commandExists(QStringLiteral("flatpak"));
}

Installed queryInstalled()
{
    Installed result;
    if (!available())
        return result;
    const auto r = Shell::run(QStringLiteral("flatpak"),
                              {QStringLiteral("list"), QStringLiteral("--app"),
                               QStringLiteral("--columns=application,installation")},
                              30000);
    for (const QString &line : r.out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const auto cols = line.split(QLatin1Char('\t'));
        if (cols.isEmpty() || cols.at(0).trimmed().isEmpty())
            continue;
        const QString id = cols.at(0).trimmed();
        if (cols.size() > 1 && cols.at(1).trimmed() == QLatin1String("user"))
            result.user.insert(id);
        else
            result.system.insert(id);
    }
    return result;
}

QString ensureScript(const PackageManager &pm)
{
    QString script = QStringLiteral("if ! command -v flatpak >/dev/null 2>&1; then\n");
    const QString install = pm.supportsNative() ? pm.installScript({QStringLiteral("flatpak")}) : QString();
    if (install.isEmpty()) {
        script += Shell::echo(QCoreApplication::translate("Flatpak", "Flatpak is not installed and cannot be installed automatically."))
                  + QStringLiteral("\nexit 1\n");
    } else {
        script += install + QLatin1Char('\n');
    }
    script += QStringLiteral("fi\n");
    script += QStringLiteral("flatpak remote-add --if-not-exists flathub ") + QLatin1String(FlathubUrl);
    return script;
}

QString installScript(const QStringList &ids)
{
    return QStringLiteral("flatpak install -y --noninteractive flathub ") + Shell::quoteList(ids);
}

QString removeSystemScript(const QStringList &ids)
{
    return QStringLiteral("flatpak uninstall -y --noninteractive --system ") + Shell::quoteList(ids);
}

QString removeUserScript(const QStringList &ids)
{
    return QStringLiteral("flatpak uninstall -y --noninteractive --user ") + Shell::quoteList(ids);
}

QString updateScript()
{
    return QStringLiteral("flatpak update -y --noninteractive --system");
}

QString repairScript()
{
    return QStringLiteral("flatpak repair --system\nflatpak uninstall -y --noninteractive --unused --system");
}

}
