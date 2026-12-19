#include "autostart.h"
#include "appinfo.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace {

QString desktopFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/autostart/")
           + QLatin1String(AppInfo::Id) + QStringLiteral(".desktop");
}

}

namespace Autostart {

bool isEnabled()
{
    return QFile::exists(desktopFilePath());
}

bool setEnabled(bool enabled)
{
    const QString path = desktopFilePath();
    if (!enabled)
        return !QFile::exists(path) || QFile::remove(path);

    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    const QString content = QStringLiteral("[Desktop Entry]\n"
                                           "Type=Application\n"
                                           "Name=%1\n"
                                           "Exec=\"%2\"\n"
                                           "Icon=%3\n"
                                           "Terminal=false\n"
                                           "X-GNOME-Autostart-enabled=true\n")
                                .arg(QLatin1String(AppInfo::DisplayName), QCoreApplication::applicationFilePath(),
                                     QLatin1String(AppInfo::Id));
    return f.write(content.toUtf8()) > 0;
}

}
