#include "servicemanager.h"
#include "shell.h"

#include <QDir>
#include <QFileInfo>

namespace {

QString unitName(const QString &service)
{
    return service.contains(QLatin1Char('.')) ? service : service + QStringLiteral(".service");
}

QStringList systemctlArgs(bool user, std::initializer_list<QString> rest)
{
    QStringList args;
    if (user)
        args << QStringLiteral("--user");
    for (const QString &a : rest)
        args << a;
    return args;
}

}

ServiceManager::ServiceManager()
{
    if (QFileInfo::exists(QStringLiteral("/run/systemd/system"))) {
        m_init = InitSystem::Systemd;
    } else if (QFileInfo::exists(QStringLiteral("/run/openrc")) || Shell::commandExists(QStringLiteral("rc-update"))) {
        m_init = InitSystem::OpenRC;
    } else if (QFileInfo::exists(QStringLiteral("/run/runit")) || Shell::commandExists(QStringLiteral("sv"))) {
        m_init = InitSystem::Runit;
        if (QFileInfo::exists(QStringLiteral("/etc/runit/sv"))) { // Artix
            m_runitSvDir = QStringLiteral("/etc/runit/sv");
            m_runitLinkDir = QStringLiteral("/run/runit/service");
        } else { // Void
            m_runitSvDir = QStringLiteral("/etc/sv");
            m_runitLinkDir = QStringLiteral("/var/service");
        }
    }
}

QString ServiceManager::initName() const
{
    switch (m_init) {
    case InitSystem::Systemd: return QStringLiteral("systemd");
    case InitSystem::OpenRC: return QStringLiteral("OpenRC");
    case InitSystem::Runit: return QStringLiteral("runit");
    case InitSystem::Unknown: break;
    }
    return QStringLiteral("?");
}

QString ServiceManager::initKey() const
{
    return initName().toLower();
}

bool ServiceManager::exists(const QString &service, bool user) const
{
    switch (m_init) {
    case InitSystem::Systemd: {
        const auto r = Shell::run(QStringLiteral("systemctl"),
                                  systemctlArgs(user, {QStringLiteral("list-unit-files"), QStringLiteral("--no-legend"),
                                                       QStringLiteral("--no-pager"), unitName(service)}));
        return !r.out.trimmed().isEmpty();
    }
    case InitSystem::OpenRC:
        return !user && QFileInfo::exists(QStringLiteral("/etc/init.d/") + service);
    case InitSystem::Runit:
        return !user && QFileInfo(m_runitSvDir + QLatin1Char('/') + service).isDir();
    case InitSystem::Unknown: break;
    }
    return false;
}

bool ServiceManager::isEnabled(const QString &service, bool user) const
{
    switch (m_init) {
    case InitSystem::Systemd: {
        const auto r = Shell::run(QStringLiteral("systemctl"),
                                  systemctlArgs(user, {QStringLiteral("is-enabled"), unitName(service)}));
        const QString state = r.out.trimmed();
        return state == QLatin1String("enabled") || state == QLatin1String("enabled-runtime")
               || state == QLatin1String("alias");
    }
    case InitSystem::OpenRC:
        return QFileInfo::exists(QStringLiteral("/etc/runlevels/default/") + service);
    case InitSystem::Runit:
        return QFileInfo::exists(m_runitLinkDir + QLatin1Char('/') + service);
    case InitSystem::Unknown: break;
    }
    return false;
}

QString ServiceManager::toggleScript(const QString &service, bool enable, bool user) const
{
    const QString s = Shell::quote(service);
    switch (m_init) {
    case InitSystem::Systemd: {
        const QString base = user ? QStringLiteral("systemctl --user ") : QStringLiteral("systemctl ");
        return base + (enable ? QStringLiteral("enable --now ") : QStringLiteral("disable --now ")) + Shell::quote(unitName(service));
    }
    case InitSystem::OpenRC:
        return enable ? QStringLiteral("rc-update add %1 default\nrc-service %1 start").arg(s)
                      : QStringLiteral("rc-service %1 stop || true\nrc-update del %1 default").arg(s);
    case InitSystem::Runit:
        return enable ? QStringLiteral("ln -sfn %1/%2 %3/").arg(m_runitSvDir, s, m_runitLinkDir)
                      : QStringLiteral("rm -f %1/%2").arg(m_runitLinkDir, s);
    case InitSystem::Unknown: break;
    }
    return {};
}
