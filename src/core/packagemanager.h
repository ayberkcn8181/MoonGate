#pragma once

#include "distro.h"

#include <QSet>
#include <QString>
#include <QStringList>

#include <memory>

// Abstraction over the native package manager of the running distribution.
// Every *Script() method returns a POSIX sh snippet meant to run as root, or an
// empty string when the action is not supported on this backend.
class PackageManager
{
public:
    explicit PackageManager(DistroInfo distro);
    virtual ~PackageManager() = default;

    virtual QString name() const = 0;
    virtual bool supportsNative() const { return true; }
    virtual bool needsReboot() const { return false; }

    virtual QString installScript(const QStringList &pkgs) const = 0;
    virtual QString removeScript(const QStringList &pkgs) const = 0;
    virtual QString updateScript() const = 0;
    virtual QString refreshScript() const { return {}; }
    virtual QString cleanCacheScript() const { return {}; }
    virtual QString removeLockScript() const { return {}; }
    virtual QString keyringScript() const { return {}; }
    virtual QString orphansScript() const { return {}; }
    virtual QString repairScript() const { return {}; }

    // Names of installed packages; runs unprivileged, may block (call off the GUI thread).
    virtual QSet<QString> queryInstalled() const = 0;

    const DistroInfo &distro() const { return m_distro; }

    static std::unique_ptr<PackageManager> create(const DistroInfo &distro);

protected:
    // Builds a loop that only installs packages for which `check` (a command
    // using "$p") succeeds, then runs `install $PKGS`.
    static QString filteredInstall(const QStringList &pkgs, const QString &check, const QString &install);
    static QString refuseIfRunning(const QStringList &processes);
    static QSet<QString> linesToSet(const QString &text);

    DistroInfo m_distro;
};
