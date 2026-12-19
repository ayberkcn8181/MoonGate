#pragma once

#include "distro.h"
#include "packagemanager.h"
#include "servicemanager.h"

#include <QString>

#include <memory>

// Everything the pages need to know about the running system.
struct AppContext {
    DistroInfo distro;
    std::unique_ptr<PackageManager> pm;
    ServiceManager services;
    QString language; // "en" or "tr"

    static std::unique_ptr<AppContext> create(const QString &language);

    // Picks "<key>_<lang>" from a JSON-like map if present, otherwise "<key>".
    template<typename Map>
    QString localized(const Map &obj, const QString &key) const
    {
        const QString lk = key + QLatin1Char('_') + language;
        if (obj.contains(lk))
            return obj.value(lk).toString();
        return obj.value(key).toString();
    }
};
