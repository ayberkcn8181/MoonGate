#include "appcatalog.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

QString localized(const QJsonObject &obj, const QString &key, const QString &lang)
{
    const QString lk = key + QLatin1Char('_') + lang;
    if (obj.contains(lk))
        return obj.value(lk).toString();
    return obj.value(key).toString();
}

QStringList toList(const QJsonValue &v)
{
    if (v.isString())
        return {v.toString()};
    QStringList l;
    for (const QJsonValue &e : v.toArray())
        l << e.toString();
    return l;
}

}

QStringList AppEntry::nativePackages(const DistroInfo &d) const
{
    for (const QString &key : d.lookupKeys()) {
        if (auto it = packages.constFind(key); it != packages.constEnd())
            return *it; // an explicit empty list means "not available here"
    }
    return {};
}

QString AppEntry::preScript(const DistroInfo &d) const
{
    for (const QString &key : d.lookupKeys()) {
        if (auto it = preScripts.constFind(key); it != preScripts.constEnd())
            return *it;
    }
    return {};
}

AppCatalog AppCatalog::load(const QString &language)
{
    AppCatalog catalog;
    QFile f(QStringLiteral(":/apps.json"));
    if (!f.open(QIODevice::ReadOnly))
        return catalog;
    const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();

    for (const QJsonValue &cv : root.value(QStringLiteral("categories")).toArray()) {
        const QJsonObject co = cv.toObject();
        AppCategory cat;
        cat.id = co.value(QStringLiteral("id")).toString();
        cat.name = localized(co, QStringLiteral("name"), language);
        cat.icon = co.value(QStringLiteral("icon")).toString();

        for (const QJsonValue &av : co.value(QStringLiteral("apps")).toArray()) {
            const QJsonObject ao = av.toObject();
            AppEntry app;
            app.id = ao.value(QStringLiteral("id")).toString();
            app.name = ao.value(QStringLiteral("name")).toString();
            app.description = localized(ao, QStringLiteral("desc"), language);
            app.icon = ao.value(QStringLiteral("icon")).toString();
            app.flatpak = ao.value(QStringLiteral("flatpak")).toString();
            const QJsonObject pk = ao.value(QStringLiteral("packages")).toObject();
            for (auto it = pk.begin(); it != pk.end(); ++it)
                app.packages.insert(it.key(), toList(it.value()));
            const QJsonObject pre = ao.value(QStringLiteral("pre")).toObject();
            for (auto it = pre.begin(); it != pre.end(); ++it)
                app.preScripts.insert(it.key(), it.value().toString());
            cat.apps << app;
        }
        catalog.m_categories << cat;
    }
    return catalog;
}

const AppEntry *AppCatalog::find(const QString &id) const
{
    for (const AppCategory &c : m_categories)
        for (const AppEntry &a : c.apps)
            if (a.id == id)
                return &a;
    return nullptr;
}
