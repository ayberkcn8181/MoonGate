#pragma once

#include "appcatalog.h"
#include "flatpak.h"
#include "step.h"

#include <QSet>

struct AppContext;

namespace Installer {

enum class Source { None, Native, Flatpak };

struct InstalledState {
    QSet<QString> native;
    Flatpak::Installed flatpak;
};

InstalledState queryInstalledState(const AppContext &ctx); // blocking

// Where the app would come from if installed now.
Source installSource(const AppContext &ctx, const AppEntry &app, bool preferFlatpak);
// Where an installed app came from (None = not installed).
Source installedSource(const AppContext &ctx, const AppEntry &app, const InstalledState &state);

// Builds the privileged/unprivileged steps to apply the requested changes.
// Apps that cannot be installed are appended to `skipped`.
StepList buildSteps(const AppContext &ctx, const QList<const AppEntry *> &install,
                    const QList<const AppEntry *> &remove, const InstalledState &state, bool preferFlatpak,
                    QStringList *skipped = nullptr);

}
