#pragma once

#include <QString>

enum class InitSystem { Systemd, OpenRC, Runit, Unknown };

// Thin wrapper around the init system: query and toggle services.
class ServiceManager
{
public:
    ServiceManager();

    InitSystem init() const { return m_init; }
    QString initName() const;
    QString initKey() const; // "systemd", "openrc", "runit"

    bool supportsUserServices() const { return m_init == InitSystem::Systemd; }

    bool exists(const QString &service, bool user = false) const;
    bool isEnabled(const QString &service, bool user = false) const;

    // Returns a script enabling+starting / disabling+stopping a service.
    // System services need root; user services must run unprivileged.
    QString toggleScript(const QString &service, bool enable, bool user = false) const;

private:
    InitSystem m_init = InitSystem::Unknown;
    QString m_runitSvDir;   // where service definitions live
    QString m_runitLinkDir; // where enabled services are linked
};
