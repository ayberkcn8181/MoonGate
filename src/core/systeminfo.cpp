#include "systeminfo.h"
#include "appcontext.h"
#include "flatpak.h"
#include "shell.h"

#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QSysInfo>

#include <sys/utsname.h>

namespace {

QString cpuModel()
{
    const QString info = Shell::readFile(QStringLiteral("/proc/cpuinfo"));
    QString model;
    int threads = 0;
    for (const QString &line : info.split(QLatin1Char('\n'))) {
        if (line.startsWith(QLatin1String("processor")))
            ++threads;
        if (model.isEmpty() && (line.startsWith(QLatin1String("model name")) || line.startsWith(QLatin1String("Model"))))
            model = line.section(QLatin1Char(':'), 1).trimmed();
    }
    if (model.isEmpty())
        model = QSysInfo::currentCpuArchitecture();
    return threads > 0 ? QStringLiteral("%1 (%2)").arg(model).arg(threads) : model;
}

QStringList gpus()
{
    QStringList result;
    if (Shell::commandExists(QStringLiteral("lspci"))) {
        static const QRegularExpression re(QStringLiteral("(VGA compatible controller|3D controller|Display controller)[^:]*: (.+)$"));
        const auto out = Shell::run(QStringLiteral("lspci")).out;
        for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const auto m = re.match(line);
            if (m.hasMatch())
                result << m.captured(2).trimmed();
        }
    }
    if (result.isEmpty()) {
        // Fallback: vendor ids from sysfs.
        const QDir drm(QStringLiteral("/sys/class/drm"));
        for (const QString &card : drm.entryList({QStringLiteral("card?")}, QDir::Dirs | QDir::System)) {
            const QString vendor = Shell::readFile(drm.filePath(card) + QStringLiteral("/device/vendor")).trimmed();
            if (vendor == QLatin1String("0x10de")) result << QStringLiteral("NVIDIA");
            else if (vendor == QLatin1String("0x1002")) result << QStringLiteral("AMD");
            else if (vendor == QLatin1String("0x8086")) result << QStringLiteral("Intel");
            else if (!vendor.isEmpty()) result << vendor;
        }
    }
    return result;
}

QString memory()
{
    const QString info = Shell::readFile(QStringLiteral("/proc/meminfo"));
    qint64 total = 0, available = 0;
    for (const QString &line : info.split(QLatin1Char('\n'))) {
        const auto parts = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (parts.size() < 2)
            continue;
        if (parts.at(0) == QLatin1String("MemTotal:"))
            total = parts.at(1).toLongLong() * 1024;
        else if (parts.at(0) == QLatin1String("MemAvailable:"))
            available = parts.at(1).toLongLong() * 1024;
    }
    const QLocale loc;
    return QCoreApplication::translate("SystemInfo", "%1 used / %2 total")
        .arg(loc.formattedDataSize(total - available), loc.formattedDataSize(total));
}

QString uptime()
{
    const double secs = Shell::readFile(QStringLiteral("/proc/uptime")).section(QLatin1Char(' '), 0, 0).toDouble();
    const qint64 s = static_cast<qint64>(secs);
    const qint64 days = s / 86400, hours = (s % 86400) / 3600, mins = (s % 3600) / 60;
    if (days > 0)
        return QCoreApplication::translate("SystemInfo", "%1 d %2 h %3 min").arg(days).arg(hours).arg(mins);
    return QCoreApplication::translate("SystemInfo", "%1 h %2 min").arg(hours).arg(mins);
}

QString disk()
{
    const QStorageInfo root = QStorageInfo::root();
    const QLocale loc;
    return QCoreApplication::translate("SystemInfo", "%1 free / %2 total (%3)")
        .arg(loc.formattedDataSize(root.bytesAvailable()), loc.formattedDataSize(root.bytesTotal()),
             QString::fromUtf8(root.fileSystemType()));
}

}

namespace SystemInfo {

QList<Entry> collect(const AppContext &ctx)
{
    QList<Entry> e;
    struct utsname u {};
    uname(&u);

    QString os = ctx.distro.prettyName;
    if (ctx.distro.immutable)
        os += QCoreApplication::translate("SystemInfo", " (immutable)");
    e << Entry{QCoreApplication::translate("SystemInfo", "Operating system"), os};
    e << Entry{QCoreApplication::translate("SystemInfo", "Kernel"), QString::fromUtf8(u.release)};
    e << Entry{QCoreApplication::translate("SystemInfo", "Architecture"), QString::fromUtf8(u.machine)};
    e << Entry{QCoreApplication::translate("SystemInfo", "Hostname"), QSysInfo::machineHostName()};

    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP", QCoreApplication::translate("SystemInfo", "Unknown"));
    const QString session = qEnvironmentVariable("XDG_SESSION_TYPE", QCoreApplication::translate("SystemInfo", "Unknown"));
    e << Entry{QCoreApplication::translate("SystemInfo", "Desktop"), desktop};
    e << Entry{QCoreApplication::translate("SystemInfo", "Session"), session};
    e << Entry{QCoreApplication::translate("SystemInfo", "CPU"), cpuModel()};
    const QStringList g = gpus();
    for (int i = 0; i < g.size(); ++i)
        e << Entry{g.size() > 1 ? QCoreApplication::translate("SystemInfo", "GPU %1").arg(i + 1) : QCoreApplication::translate("SystemInfo", "GPU"), g.at(i)};
    e << Entry{QCoreApplication::translate("SystemInfo", "Memory"), memory()};
    e << Entry{QCoreApplication::translate("SystemInfo", "Root disk"), disk()};
    e << Entry{QCoreApplication::translate("SystemInfo", "Uptime"), uptime()};
    e << Entry{QCoreApplication::translate("SystemInfo", "Shell"), qEnvironmentVariable("SHELL")};
    e << Entry{QCoreApplication::translate("SystemInfo", "Package manager"), ctx.pm->name()};
    e << Entry{QCoreApplication::translate("SystemInfo", "Init system"), ctx.services.initName()};
    e << Entry{QCoreApplication::translate("SystemInfo", "Flatpak"), Flatpak::available() ? QCoreApplication::translate("SystemInfo", "Available") : QCoreApplication::translate("SystemInfo", "Not installed")};
    return e;
}

}
