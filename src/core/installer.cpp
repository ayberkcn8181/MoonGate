#include "installer.h"
#include "appcontext.h"

#include <QCoreApplication>

namespace Installer {

InstalledState queryInstalledState(const AppContext &ctx)
{
    InstalledState s;
    s.native = ctx.pm->queryInstalled();
    s.flatpak = Flatpak::queryInstalled();
    return s;
}

Source installSource(const AppContext &ctx, const AppEntry &app, bool preferFlatpak)
{
    const bool native = ctx.pm->supportsNative() && !app.nativePackages(ctx.distro).isEmpty();
    const bool flat = !app.flatpak.isEmpty();
    if (native && !(preferFlatpak && flat))
        return Source::Native;
    if (flat)
        return Source::Flatpak;
    return Source::None;
}

Source installedSource(const AppContext &ctx, const AppEntry &app, const InstalledState &state)
{
    const QStringList pkgs = app.nativePackages(ctx.distro);
    if (!pkgs.isEmpty() && state.native.contains(pkgs.first()))
        return Source::Native;
    if (!app.flatpak.isEmpty() && state.flatpak.contains(app.flatpak))
        return Source::Flatpak;
    return Source::None;
}

StepList buildSteps(const AppContext &ctx, const QList<const AppEntry *> &install,
                    const QList<const AppEntry *> &remove, const InstalledState &state, bool preferFlatpak,
                    QStringList *skipped)
{
    QStringList pre, nativeInstall, flatpakInstall, nativeRemove, flatpakRemoveSystem, flatpakRemoveUser;

    for (const AppEntry *app : remove) {
        switch (installedSource(ctx, *app, state)) {
        case Source::Native:
            for (const QString &p : app->nativePackages(ctx.distro))
                if (state.native.contains(p))
                    nativeRemove << p;
            break;
        case Source::Flatpak:
            if (state.flatpak.user.contains(app->flatpak))
                flatpakRemoveUser << app->flatpak;
            if (state.flatpak.system.contains(app->flatpak))
                flatpakRemoveSystem << app->flatpak;
            break;
        case Source::None:
            break;
        }
    }

    for (const AppEntry *app : install) {
        switch (installSource(ctx, *app, preferFlatpak)) {
        case Source::Native: {
            const QString p = app->preScript(ctx.distro);
            if (!p.isEmpty() && !pre.contains(p))
                pre << p;
            nativeInstall << app->nativePackages(ctx.distro);
            break;
        }
        case Source::Flatpak:
            flatpakInstall << app->flatpak;
            break;
        case Source::None:
            if (skipped)
                *skipped << app->name;
            break;
        }
    }

    QStringList root;
    if (!nativeRemove.isEmpty())
        root << ctx.pm->removeScript(nativeRemove);
    if (!flatpakRemoveSystem.isEmpty())
        root << Flatpak::removeSystemScript(flatpakRemoveSystem);
    root << pre;
    if (!nativeInstall.isEmpty())
        root << ctx.pm->installScript(nativeInstall);
    if (!flatpakInstall.isEmpty()) {
        root << Flatpak::ensureScript(*ctx.pm);
        root << Flatpak::installScript(flatpakInstall);
    }

    StepList steps;
    if (!root.isEmpty())
        steps << Step{QCoreApplication::translate("Installer", "Installing and removing applications"),
                      root.join(QLatin1Char('\n')), true};
    if (!flatpakRemoveUser.isEmpty())
        steps << Step{QCoreApplication::translate("Installer", "Removing user Flatpak applications"),
                      Flatpak::removeUserScript(flatpakRemoveUser), false};
    return steps;
}

}
