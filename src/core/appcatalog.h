#pragma once

#include "distro.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

struct AppEntry {
    QString id;
    QString name;
    QString description;
    QString icon;
    QString flatpak;                        // Flathub application id, may be empty
    QHash<QString, QStringList> packages;   // lookup key -> native package names
    QHash<QString, QString> preScripts;     // lookup key -> root script run before native install

    // Native packages for this distro; empty when not packaged natively.
    QStringList nativePackages(const DistroInfo &d) const;
    QString preScript(const DistroInfo &d) const;
};

struct AppCategory {
    QString id;
    QString name;
    QString icon;
    QList<AppEntry> apps;
};

class AppCatalog
{
public:
    // Loads the bundled catalog (":/apps.json"), localized for `language`.
    static AppCatalog load(const QString &language);

    const QList<AppCategory> &categories() const { return m_categories; }
    const AppEntry *find(const QString &id) const;

private:
    QList<AppCategory> m_categories;
};
