#pragma once

#include <QColor>
#include <QFont>
#include <QList>
#include <QObject>
#include <QString>

// Application-wide look & feel. A theme is a Qt style + palette + style sheet.
// Widgets only declare *what* they are through the dynamic "role" property
// (title, muted, section, primary, tile, link, switch, ...); each theme decides
// how those roles look, so switching themes at runtime restyles everything.
namespace Theme {

enum class Kind { Modern, Vista, Classic };
enum class Mode { Light, Dark };

struct Accent {
    QString id;
    const char *name; // translatable, context "Theme"
    QColor color;
};

const QList<Accent> &accents();
QString defaultAccentId();
QColor accentColor(const QString &id);

QString kindKey(Kind kind);
Kind kindFromKey(const QString &key);

struct Settings {
    Kind kind = Kind::Modern;
    Mode mode = Mode::Light;
    QString accent;

    static Settings load(); // defaults: Modern, light/dark from the desktop, amethyst accent
    void save() const;
};

// Applies the theme to the whole application immediately.
void apply(const Settings &settings);
const Settings &current();
QFont::Capitalization sectionCapitalization();

// Emits changed() after every apply(), for widgets that cache painted pixmaps.
class Notifier : public QObject
{
    Q_OBJECT
public:
    static Notifier *instance();
Q_SIGNALS:
    void changed();
};

}
