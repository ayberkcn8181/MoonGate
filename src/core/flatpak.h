#pragma once

#include <QSet>
#include <QString>
#include <QStringList>

class PackageManager;

namespace Flatpak {

inline constexpr const char *FlathubUrl = "https://dl.flathub.org/repo/flathub.flatpakrepo";

struct Installed {
    QSet<QString> system;
    QSet<QString> user;
    bool contains(const QString &id) const { return system.contains(id) || user.contains(id); }
};

bool available();
Installed queryInstalled(); // blocking

// Root scripts.
QString ensureScript(const PackageManager &pm); // installs flatpak if needed and adds Flathub
QString installScript(const QStringList &ids);
QString removeSystemScript(const QStringList &ids);
QString updateScript();
QString repairScript();
// User script (no root).
QString removeUserScript(const QStringList &ids);

}
