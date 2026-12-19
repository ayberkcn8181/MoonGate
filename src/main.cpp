#include "appinfo.h"
#include "core/appcontext.h"
#include "core/autostart.h"
#include "ui/mainwindow.h"
#include "ui/theme.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFile>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QStandardPaths>
#include <QTranslator>

namespace {

// The app used to be called "proje003": carry its settings and autostart entry over once.
void migrateFromOldName()
{
    QSettings settings;
    if (settings.value(QStringLiteral("migrated/proje003")).toBool())
        return;
    QSettings old(QStringLiteral("proje003"), QStringLiteral("proje003"));
    for (const QString &key : old.allKeys())
        if (!settings.contains(key))
            settings.setValue(key, old.value(key));

    const QString oldAutostart = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
                                 + QStringLiteral("/autostart/proje003.desktop");
    if (QFile::exists(oldAutostart) && QFile::remove(oldAutostart))
        Autostart::setEnabled(true);

    settings.setValue(QStringLiteral("migrated/proje003"), true);
}

QString resolveLanguage(const QString &setting)
{
    if (setting == QLatin1String("en") || setting == QLatin1String("tr"))
        return setting;
    return QLocale::system().name().startsWith(QLatin1String("tr")) ? QStringLiteral("tr") : QStringLiteral("en");
}

}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QLatin1String(AppInfo::Organization));
    QApplication::setApplicationName(QLatin1String(AppInfo::Id));
    QApplication::setApplicationDisplayName(QLatin1String(AppInfo::DisplayName));
    QApplication::setApplicationVersion(QLatin1String(AppInfo::Version));
    QApplication::setDesktopFileName(QLatin1String(AppInfo::Id));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/moongate.svg")));
    migrateFromOldName();

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Distribution-agnostic Linux welcome and maintenance app"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption langOpt(QStringLiteral("lang"), QStringLiteral("Interface language (auto, en, tr)."),
                               QStringLiteral("code"));
    parser.addOption(langOpt);
    parser.process(app);

    const QString setting = parser.isSet(langOpt)
                                ? parser.value(langOpt)
                                : QSettings().value(QStringLiteral("language"), QStringLiteral("auto")).toString();
    const QString lang = resolveLanguage(setting);

    QTranslator qtTranslator;
    QTranslator appTranslator;
    if (lang != QLatin1String("en")) {
        if (qtTranslator.load(QStringLiteral("qtbase_") + lang, QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
            QApplication::installTranslator(&qtTranslator);
        if (appTranslator.load(QStringLiteral(":/i18n/%1_%2.qm").arg(QLatin1String(AppInfo::Id), lang)))
            QApplication::installTranslator(&appTranslator);
    }

    Theme::apply(Theme::Settings::load());

    auto ctx = AppContext::create(lang);
    MainWindow window(*ctx);
    window.show();
    return QApplication::exec();
}
