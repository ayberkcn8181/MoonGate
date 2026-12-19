#pragma once

#include <QString>
#include <QStringList>

// Broad distribution families. Package names and tooling are chosen per family,
// with optional overrides for a concrete distro id (e.g. "ubuntu", "linuxmint").
enum class Family { Arch, Debian, Fedora, Suse, Void, Alpine, Solus, Gentoo, NixOS, Unknown };

struct DistroInfo {
    QString id;            // ID=
    QStringList idLike;    // ID_LIKE=
    QString name;          // NAME=
    QString prettyName;    // PRETTY_NAME=
    QString version;       // VERSION=
    QString versionId;     // VERSION_ID=
    QString variant;       // VARIANT=
    QString logo;          // LOGO= (icon theme name)
    QString homeUrl;
    QString documentationUrl;
    QString supportUrl;
    QString bugReportUrl;
    QString privacyPolicyUrl;

    Family family = Family::Unknown;
    bool immutable = false; // rpm-ostree / image based system

    QString familyKey() const;
    // Keys used to look up per-distro data, most specific first:
    // [ID, ID_LIKE..., family key]
    QStringList lookupKeys() const;

    static DistroInfo detect();
    static QString familyKey(Family f);
};
