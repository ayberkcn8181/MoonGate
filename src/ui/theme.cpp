#include "theme.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QLabel>
#include <QGuiApplication>
#include <QIcon>
#include <QPalette>
#include <QSettings>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

#include <algorithm>
#include <cmath>

namespace Theme {

namespace {

Settings g_current;
QString g_originalIconTheme;
QFont g_originalFont;
bool g_fontSaved = false;

// ------------------------------------------------------------ color utils --
QString hex(const QColor &c)
{
    return c.name(QColor::HexRgb);
}

QColor mix(const QColor &a, const QColor &b, double t) // t = weight of a
{
    return QColor::fromRgbF(a.redF() * t + b.redF() * (1 - t), a.greenF() * t + b.greenF() * (1 - t),
                            a.blueF() * t + b.blueF() * (1 - t));
}

double luminance(const QColor &c)
{
    auto ch = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * ch(c.redF()) + 0.7152 * ch(c.greenF()) + 0.0722 * ch(c.blueF());
}

double contrast(const QColor &a, const QColor &b)
{
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

// ------------------------------------------------------- generated assets --
QString assetDir()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (dir.isEmpty())
        dir = QDir::tempPath() + QStringLiteral("/moongate");
    dir += QStringLiteral("/theme");
    QDir().mkpath(dir);
    return dir;
}

// The file name contains the colors: Qt caches style sheet images by path.
QString asset(const QString &name, const QString &svg)
{
    const QString path = assetDir() + QLatin1Char('/') + name + QStringLiteral(".svg");
    if (!QFileInfo::exists(path)) {
        QFile f(path);
        if (f.open(QIODevice::WriteOnly))
            f.write(svg.toUtf8());
    }
    return path;
}

QString checkIcon(const QColor &c)
{
    return asset(QStringLiteral("check-") + hex(c).mid(1),
                 QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' width='18' height='18' viewBox='0 0 18 18'>"
                                "<path d='M4.5 9.4l3 3 6-6.8' fill='none' stroke='%1' stroke-width='2.2' "
                                "stroke-linecap='round' stroke-linejoin='round'/></svg>")
                     .arg(hex(c)));
}

QString chevron(const QColor &c, bool down)
{
    const QString path = down ? QStringLiteral("M2.5 4.5L6 8l3.5-3.5") : QStringLiteral("M4.5 2.5L8 6l-3.5 3.5");
    return asset((down ? QStringLiteral("chevron-down-") : QStringLiteral("chevron-right-")) + hex(c).mid(1),
                 QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' width='12' height='12' viewBox='0 0 12 12'>"
                                "<path d='%1' fill='none' stroke='%2' stroke-width='1.6' stroke-linecap='round' "
                                "stroke-linejoin='round'/></svg>")
                     .arg(path, hex(c)));
}

QString switchIcon(const QColor &track, const QColor &knob, bool on)
{
    return asset(QStringLiteral("switch-%1-%2-%3").arg(on ? QStringLiteral("on") : QStringLiteral("off"), hex(track).mid(1), hex(knob).mid(1)),
                 QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' width='42' height='24' viewBox='0 0 42 24'>"
                                "<rect x='1' y='1' width='40' height='22' rx='11' fill='%1'/>"
                                "<circle cx='%2' cy='12' r='8.5' fill='%3'/></svg>")
                     .arg(hex(track), on ? QStringLiteral("29") : QStringLiteral("13"), hex(knob)));
}

// ------------------------------------------------------------ icon theme --
bool iconThemeExists(const QString &name)
{
    for (const QString &dir : QIcon::themeSearchPaths())
        if (QFileInfo::exists(dir + QLatin1Char('/') + name + QStringLiteral("/index.theme")))
            return true;
    return false;
}

// Pick the light/dark variant of the user's icon theme (e.g. Papirus <-> Papirus-Dark)
// so that symbolic icons stay visible on our background.
void adjustIconTheme(bool dark)
{
    if (g_originalIconTheme.isEmpty())
        g_originalIconTheme = QIcon::themeName();
    QString base = g_originalIconTheme;
    for (const QString &suffix : {QStringLiteral("-Dark"), QStringLiteral("-dark")})
        if (base.endsWith(suffix))
            base.chop(suffix.size());

    QStringList candidates;
    if (dark)
        candidates << base + QStringLiteral("-Dark") << base + QStringLiteral("-dark");
    else if (base == QLatin1String("Papirus") || base == QLatin1String("ePapirus"))
        candidates << base + QStringLiteral("-Light") << base;
    else
        candidates << base;
    for (const QString &c : candidates) {
        if (iconThemeExists(c)) {
            QIcon::setThemeName(c);
            return;
        }
    }
    QIcon::setThemeName(g_originalIconTheme);
}

// --------------------------------------------------------------- palettes --
void setAll(QPalette &p, QPalette::ColorRole role, const QColor &c)
{
    p.setColor(QPalette::Active, role, c);
    p.setColor(QPalette::Inactive, role, c);
    p.setColor(QPalette::Disabled, role, c);
}

QString fill(QString qss, QList<QPair<QString, QString>> tokens)
{
    // Longest token first so "@accentSoft" is not eaten by "@accent".
    std::sort(tokens.begin(), tokens.end(), [](const auto &a, const auto &b) { return a.first.size() > b.first.size(); });
    for (const auto &[k, v] : tokens)
        qss.replace(k, v);
    return qss;
}

// ================================================================ MODERN ==
void applyModern(const Settings &s)
{
    const bool dark = s.mode == Mode::Dark;
    const QColor accent = accentColor(s.accent);

    const QColor window = dark ? QColor(0x15, 0x13, 0x1c) : QColor(0xf6, 0xf5, 0xfa);
    const QColor sidebar = dark ? QColor(0x1b, 0x18, 0x24) : QColor(0xee, 0xec, 0xf6);
    const QColor card = dark ? QColor(0x20, 0x1d, 0x2a) : QColor(0xff, 0xff, 0xff);
    const QColor base = dark ? QColor(0x1a, 0x17, 0x22) : QColor(0xff, 0xff, 0xff);
    const QColor alt = dark ? QColor(0x1e, 0x1b, 0x27) : QColor(0xfa, 0xf9, 0xfd);
    const QColor text = dark ? QColor(0xec, 0xe9, 0xf4) : QColor(0x1d, 0x1b, 0x26);
    const QColor muted = dark ? QColor(0x9a, 0x95, 0xad) : QColor(0x6c, 0x68, 0x7e);
    const QColor border = dark ? QColor(0x2d, 0x29, 0x3a) : QColor(0xe4, 0xe1, 0xee);
    const QColor borderStrong = dark ? QColor(0x3d, 0x38, 0x4d) : QColor(0xd2, 0xce, 0xdf);
    const QColor hover = dark ? QColor(0x2a, 0x26, 0x36) : QColor(0xec, 0xe9, 0xf5);
    const QColor scroll = dark ? QColor(0x3f, 0x3a, 0x51) : QColor(0xcd, 0xc9, 0xdb);

    const QColor accentSoft = mix(accent, card, dark ? 0.24 : 0.13);
    const QColor accentSoftHover = mix(accent, card, dark ? 0.32 : 0.20);
    const QColor navSelected = dark ? accentSoft : mix(accent, sidebar, 0.22);
    const QColor accentFg = dark ? accent.lighter(140) : accent.darker(125);
    const QColor accentHover = dark ? accent.lighter(112) : accent.darker(110);
    const QColor accentPressed = dark ? accent.darker(110) : accent.darker(125);
    const QColor white(Qt::white);
    const QColor accentText = contrast(accent, white) >= 3.0 ? white : QColor(0x1d, 0x1b, 0x26);
    const QColor switchOff = dark ? QColor(0x45, 0x40, 0x56) : QColor(0xd4, 0xd0, 0xe0);

    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QPalette p;
    setAll(p, QPalette::Window, window);
    setAll(p, QPalette::WindowText, text);
    setAll(p, QPalette::Base, base);
    setAll(p, QPalette::AlternateBase, alt);
    setAll(p, QPalette::Text, text);
    setAll(p, QPalette::Button, card);
    setAll(p, QPalette::ButtonText, text);
    setAll(p, QPalette::BrightText, white);
    setAll(p, QPalette::Highlight, accent);
    setAll(p, QPalette::HighlightedText, accentText);
    setAll(p, QPalette::Link, accentFg);
    setAll(p, QPalette::LinkVisited, accentFg);
    setAll(p, QPalette::ToolTipBase, card);
    setAll(p, QPalette::ToolTipText, text);
    setAll(p, QPalette::PlaceholderText, muted);
    setAll(p, QPalette::Light, card.lighter(110));
    setAll(p, QPalette::Midlight, hover);
    setAll(p, QPalette::Mid, borderStrong);
    setAll(p, QPalette::Dark, scroll);
    setAll(p, QPalette::Shadow, dark ? QColor(0, 0, 0) : QColor(0x9a, 0x96, 0xa8));
    p.setColor(QPalette::Disabled, QPalette::WindowText, muted);
    p.setColor(QPalette::Disabled, QPalette::Text, muted);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    p.setColor(QPalette::Disabled, QPalette::Highlight, borderStrong);
    QApplication::setPalette(p);

    static const QString qss = QString::fromUtf8(R"QSS(
QMainWindow, QDialog, QMessageBox { background: @window; }
QToolTip { background: @card; color: @text; border: 1px solid @border; border-radius: 6px; padding: 5px 8px; }

/* ---------- sidebar ---------- */
QWidget#sidebar { background: @sidebar; border-right: 1px solid @border; }
QLabel#appName { font-weight: 700; font-size: 15px; color: @text; }
QLabel#appTagline { color: @muted; }
QListWidget#nav { background: transparent; border: none; outline: 0; padding: 4px 12px; }
QListWidget#nav::item { padding: 9px 10px; margin: 2px 0; border-radius: 10px; color: @text; border: none; }
QListWidget#nav::item:hover { background: @hover; }
QListWidget#nav::item:selected { background: @navSelected; color: @accentFg; font-weight: 600; }

/* ---------- typography ---------- */
QLabel[role="title"] { font-weight: 700; color: @text; }
QLabel[role="muted"] { color: @muted; }
QLabel[role="section"] { color: @accentFg; font-weight: 700; }
QLabel[role="badge"] { background: @accentSoft; color: @accentFg; border-radius: 9px; padding: 2px 9px; font-weight: 600; }
QFrame[role="separator"] { background: @border; border: none; min-height: 1px; max-height: 1px; }

/* ---------- surfaces ---------- */
QScrollArea { background: transparent; border: none; }
QWidget#scrollContent { background: transparent; }
QFrame#hero { border: 1px solid @border; border-radius: 18px;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 @accentSoftHover, stop:0.55 @card, stop:1 @card); }
QWidget#footer { background: @window; border-top: 1px solid @border; }
QGroupBox { background: @card; border: 1px solid @border; border-radius: 14px; margin-top: 30px; padding: 14px 16px 14px 16px; font-weight: 600; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 6px; top: 6px; padding: 0 2px; color: @text; }

/* ---------- buttons ---------- */
QPushButton { background: @card; color: @text; border: 1px solid @borderStrong; border-radius: 10px; padding: 7px 16px; min-height: 18px; }
QPushButton:hover { background: @hover; border-color: @accent; }
QPushButton:pressed { background: @accentSoft; }
QPushButton:focus { border-color: @accent; outline: none; }
QPushButton:disabled { color: @muted; background: @window; border-color: @border; }
QPushButton[role="primary"], QDialog QPushButton:default { background: @accent; color: @accentText; border: 1px solid @accent; font-weight: 600; }
QPushButton[role="primary"]:hover, QDialog QPushButton:default:hover { background: @accentHover; border-color: @accentHover; }
QPushButton[role="primary"]:pressed { background: @accentPressed; }
QPushButton[role="primary"]:disabled { background: @accentSoft; color: @muted; border-color: @accentSoft; }
QPushButton[role="tile"] { background: @card; border: 1px solid @border; border-radius: 14px; padding: 14px 16px; text-align: left; font-weight: 600; }
QPushButton[role="tile"]:hover { border-color: @accent; background: @accentSoft; color: @accentFg; }
QPushButton[role="link"] { background: transparent; border: 1px solid transparent; border-radius: 8px; padding: 6px 10px; text-align: left; }
QPushButton[role="link"]:hover { background: @accentSoft; color: @accentFg; border-color: transparent; }
QPushButton[role="segment"] { border-radius: 10px; padding: 7px 18px; }
QPushButton[role="segment"]:checked { background: @accent; color: @accentText; border-color: @accent; font-weight: 600; }
QToolButton[role="themeCard"] { background: @card; border: 2px solid @border; border-radius: 14px; padding: 10px; color: @text; font-weight: 600; }
QToolButton[role="themeCard"]:hover { border-color: @accentHover; }
QToolButton[role="themeCard"]:checked { border-color: @accent; background: @accentSoft; color: @accentFg; }

/* ---------- inputs ---------- */
QLineEdit, QComboBox, QPlainTextEdit, QTextEdit, QSpinBox {
  background: @base; color: @text; border: 1px solid @borderStrong; border-radius: 10px; padding: 6px 10px;
  selection-background-color: @accent; selection-color: @accentText; }
QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: @accent; }
QLineEdit:disabled, QComboBox:disabled { color: @muted; background: @window; border-color: @border; }
QComboBox { padding-right: 28px; }
QComboBox:hover { border-color: @accent; }
QComboBox::drop-down { border: none; width: 26px; subcontrol-origin: padding; subcontrol-position: center right; }
QComboBox::down-arrow { image: url(@iconChevronDown); width: 12px; height: 12px; }
QComboBox QAbstractItemView { background: @card; color: @text; border: 1px solid @border; padding: 4px; outline: 0;
  selection-background-color: @accentSoft; selection-color: @accentFg; }
QPlainTextEdit#log { background: @base; border-radius: 12px; padding: 8px; }

/* ---------- check boxes & switches ---------- */
QCheckBox { spacing: 9px; color: @text; }
QCheckBox::indicator, QTreeView::indicator { width: 18px; height: 18px; border-radius: 6px; border: 1px solid @borderStrong; background: @base; }
QCheckBox::indicator:hover, QTreeView::indicator:hover { border-color: @accent; }
QCheckBox::indicator:checked, QTreeView::indicator:checked { background: @accent; border-color: @accent; image: url(@iconCheck); }
QCheckBox::indicator:disabled, QTreeView::indicator:disabled { background: @window; border-color: @border; }
QCheckBox::indicator:checked:disabled, QTreeView::indicator:checked:disabled { background: @borderStrong; border-color: @borderStrong; }
QCheckBox[role="switch"]::indicator { width: 42px; height: 24px; border: none; border-radius: 0; background: transparent; image: url(@iconSwitchOff); }
QCheckBox[role="switch"]::indicator:checked { image: url(@iconSwitchOn); }
QCheckBox[role="switch"]::indicator:disabled { image: url(@iconSwitchDisabled); }

/* ---------- lists & trees ---------- */
QTreeView, QListView { background: @base; alternate-background-color: @alt; color: @text; border: 1px solid @border; border-radius: 12px; padding: 4px; outline: 0; }
QTreeView::item { padding: 5px 2px; border: none; }
QTreeView::item:hover { background: @hover; }
QTreeView::item:selected { background: @accentSoft; color: @text; }
QTreeView::branch { background: transparent; }
QTreeView::branch:selected { background: @accentSoft; }
QTreeView::branch:has-children:closed { image: url(@iconChevronRight); }
QTreeView::branch:has-children:open { image: url(@iconChevronDown); }
QHeaderView { background: transparent; border: none; }
QHeaderView::section { background: @base; color: @muted; border: none; border-bottom: 1px solid @border; padding: 7px 8px; font-weight: 600; }

/* ---------- scroll bars ---------- */
QScrollBar:vertical { background: transparent; width: 12px; margin: 3px; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 3px; }
QScrollBar::handle:vertical { background: @scroll; border-radius: 3px; min-height: 32px; }
QScrollBar::handle:horizontal { background: @scroll; border-radius: 3px; min-width: 32px; }
QScrollBar::handle:hover { background: @muted; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }

/* ---------- progress ---------- */
QProgressBar { background: @hover; border: none; border-radius: 3px; max-height: 6px; }
QProgressBar::chunk { background: @accent; border-radius: 3px; }
)QSS");

    const QString out = fill(qss, {
        {QStringLiteral("@window"), hex(window)},
        {QStringLiteral("@sidebar"), hex(sidebar)},
        {QStringLiteral("@card"), hex(card)},
        {QStringLiteral("@base"), hex(base)},
        {QStringLiteral("@alt"), hex(alt)},
        {QStringLiteral("@text"), hex(text)},
        {QStringLiteral("@muted"), hex(muted)},
        {QStringLiteral("@border"), hex(border)},
        {QStringLiteral("@borderStrong"), hex(borderStrong)},
        {QStringLiteral("@hover"), hex(hover)},
        {QStringLiteral("@scroll"), hex(scroll)},
        {QStringLiteral("@accent"), hex(accent)},
        {QStringLiteral("@accentSoft"), hex(accentSoft)},
        {QStringLiteral("@accentSoftHover"), hex(accentSoftHover)},
        {QStringLiteral("@navSelected"), hex(navSelected)},
        {QStringLiteral("@accentFg"), hex(accentFg)},
        {QStringLiteral("@accentHover"), hex(accentHover)},
        {QStringLiteral("@accentPressed"), hex(accentPressed)},
        {QStringLiteral("@accentText"), hex(accentText)},
        {QStringLiteral("@iconCheck"), checkIcon(accentText)},
        {QStringLiteral("@iconChevronDown"), chevron(muted, true)},
        {QStringLiteral("@iconChevronRight"), chevron(muted, false)},
        {QStringLiteral("@iconSwitchOn"), switchIcon(accent, white, true)},
        {QStringLiteral("@iconSwitchOff"), switchIcon(switchOff, white, false)},
        {QStringLiteral("@iconSwitchDisabled"), switchIcon(border, borderStrong, false)},
    });
    qApp->setStyleSheet(out);
    adjustIconTheme(dark);
}

// ================================================================= VISTA ==
// Aero-era details: glossy two-tone gradients, light-blue "explorer" selection,
// beveled check boxes, hollow/filled tree triangles, Segoe UI when available.

enum class VistaState { Normal, Hover, Disabled };

QString vistaCheckBox(bool checked, VistaState st)
{
    QString outer = QStringLiteral("#8f8f8f"), fillTop = QStringLiteral("#cbcfd5"), fillBottom = QStringLiteral("#f7f7f7"),
            inner = QStringLiteral("#aeb3b9"), mark = QStringLiteral("#2b3f72"), bg = QStringLiteral("#f4f4f4");
    if (st == VistaState::Hover) {
        outer = QStringLiteral("#3c7fb1");
        fillTop = QStringLiteral("#b1dff9");
        fillBottom = QStringLiteral("#e9f7fe");
        inner = QStringLiteral("#79c6f9");
        bg = QStringLiteral("#f7fbfe");
    } else if (st == VistaState::Disabled) {
        outer = QStringLiteral("#bcbcbc");
        fillTop = fillBottom = QStringLiteral("#f0f0f0");
        inner = QStringLiteral("#e1e1e1");
        mark = QStringLiteral("#a0a0a0");
    }
    const QString name = QStringLiteral("vista-check-%1-%2").arg(checked ? 1 : 0).arg(static_cast<int>(st));
    QString svg = QStringLiteral(
                      "<svg xmlns='http://www.w3.org/2000/svg' width='13' height='13' viewBox='0 0 13 13'>"
                      "<defs><linearGradient id='g' x1='0' y1='0' x2='1' y2='1'>"
                      "<stop offset='0' stop-color='%1'/><stop offset='1' stop-color='%2'/></linearGradient></defs>"
                      "<rect x='0.5' y='0.5' width='12' height='12' fill='%3' stroke='%4'/>"
                      "<rect x='2.5' y='2.5' width='8' height='8' fill='url(#g)' stroke='%5'/>")
                      .arg(fillTop, fillBottom, bg, outer, inner);
    if (checked)
        svg += QStringLiteral("<path d='M3.2 6.6L5.4 9 9.9 3.6' fill='none' stroke='%1' stroke-width='1.9' "
                              "stroke-linecap='round' stroke-linejoin='round'/>")
                   .arg(mark);
    svg += QStringLiteral("</svg>");
    return asset(name, svg);
}

QString vistaBranch(bool open, bool hover)
{
    const QString name = QStringLiteral("vista-branch-%1-%2").arg(open ? 1 : 0).arg(hover ? 1 : 0);
    QString shape;
    if (open)
        shape = QStringLiteral("<path d='M11 5.5L11 11 5.5 11Z' fill='%1' stroke='%2' stroke-linejoin='round'/>")
                    .arg(hover ? QStringLiteral("#82dfff") : QStringLiteral("#595959"),
                         hover ? QStringLiteral("#1cc4f7") : QStringLiteral("#262626"));
    else
        shape = QStringLiteral("<path d='M6.5 4L10.5 8 6.5 12Z' fill='#ffffff' stroke='%1' stroke-linejoin='round'/>")
                    .arg(hover ? QStringLiteral("#1cc4f7") : QStringLiteral("#a6a6a6"));
    return asset(name, QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' width='16' height='16' viewBox='0 0 16 16'>%1</svg>")
                           .arg(shape));
}

QString vistaArrow(const QString &dir, const QColor &color)
{
    QString path;
    if (dir == QLatin1String("up")) path = QStringLiteral("M0.5 4.5L4 1 7.5 4.5Z");
    else if (dir == QLatin1String("down")) path = QStringLiteral("M0.5 1L4 4.5 7.5 1Z");
    else if (dir == QLatin1String("left")) path = QStringLiteral("M4.5 0.5L1 4 4.5 7.5Z");
    else path = QStringLiteral("M1 0.5L4.5 4 1 7.5Z");
    const bool vertical = dir == QLatin1String("up") || dir == QLatin1String("down");
    return asset(QStringLiteral("vista-arrow-%1-%2").arg(dir, hex(color).mid(1)),
                 QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' width='%1' height='%2' viewBox='0 0 %1 %2'>"
                                "<path d='%3' fill='%4'/></svg>")
                     .arg(vertical ? 8 : 6)
                     .arg(vertical ? 6 : 8)
                     .arg(path, hex(color)));
}

void applyVista()
{
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QPalette p;
    setAll(p, QPalette::Window, QColor(0xff, 0xff, 0xff));
    setAll(p, QPalette::WindowText, QColor(0x1e, 0x1e, 0x1e));
    setAll(p, QPalette::Base, Qt::white);
    setAll(p, QPalette::AlternateBase, QColor(0xf3, 0xf7, 0xfc));
    setAll(p, QPalette::Text, QColor(0x1e, 0x1e, 0x1e));
    setAll(p, QPalette::Button, QColor(0xe9, 0xe9, 0xe9));
    setAll(p, QPalette::ButtonText, Qt::black);
    setAll(p, QPalette::Highlight, QColor(0x33, 0x99, 0xff));
    setAll(p, QPalette::HighlightedText, Qt::white);
    setAll(p, QPalette::Link, QColor(0x00, 0x66, 0xcc));
    setAll(p, QPalette::ToolTipBase, QColor(0xf7, 0xf9, 0xfc));
    setAll(p, QPalette::ToolTipText, QColor(0x57, 0x57, 0x57));
    setAll(p, QPalette::PlaceholderText, QColor(0x6d, 0x6d, 0x6d));
    p.setColor(QPalette::Disabled, QPalette::WindowText, QColor(0x8d, 0x8d, 0x8d));
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(0x8d, 0x8d, 0x8d));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x8d, 0x8d, 0x8d));
    QApplication::setPalette(p);

    // Segoe UI was Vista's signature typeface; Selawik is its metric-compatible open clone.
    for (const QString &family : {QStringLiteral("Segoe UI"), QStringLiteral("Selawik")}) {
        if (QFontDatabase::hasFamily(family)) {
            QFont f = g_originalFont;
            f.setFamily(family);
            QApplication::setFont(f);
            break;
        }
    }

    static const QString qss = QString::fromUtf8(R"QSS(
QDialog, QMessageBox, QMainWindow { background: #ffffff; }
QToolTip { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ffffff, stop:1 #e4e5f0); color: #575757; border: 1px solid #767676; border-radius: 3px; padding: 3px 6px; }

/* ---------- Explorer chrome: Aero glass address row + glossy command bar ---------- */
QFrame#glassBar { border: none; border-bottom: 1px solid #7a93b4;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #c4d9ee, stop:0.28 #a9c4e2, stop:0.30 #c9dcef,
    stop:0.58 #a3bfdf, stop:0.60 #bfd4ea, stop:1 #98b6d9); }
QToolButton#navBack, QToolButton#navForward { border: none; background: transparent; padding: 0; }
QFrame#addressBar { background: #ffffff; border: 1px solid #8e9cb2; border-radius: 2px; }
QLabel#breadcrumb { color: #000000; padding: 0 4px; }
QLineEdit#glassSearch { background: #ffffff; border: 1px solid #8e9cb2; border-radius: 2px; padding: 3px 6px; font-style: italic; }
QLineEdit#glassSearch:focus { font-style: normal; border-color: #3d7bad; }
QFrame#commandBar { border: none; border-bottom: 1px solid #1c3a63;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #7d9bc6, stop:0.48 #4f74a8, stop:0.5 #2d5385, stop:1 #3f6799); }
QToolButton[role="command"] { color: #ffffff; background: transparent; border: 1px solid transparent; border-radius: 2px; padding: 3px 8px; }
QToolButton[role="command"]:hover { border-color: #1f3d66;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #b2c8e6, stop:0.48 #86a7d2, stop:0.5 #5b82b8, stop:1 #7497c8); }
QToolButton[role="command"]:pressed { border-color: #16304f;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5d7fae, stop:0.5 #3a6197, stop:1 #557cb1); }

/* ---------- navigation pane (Control Panel task pane) ---------- */
QWidget#sidebar { border-right: 1px solid #a0afc3;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f4f8fd, stop:0.5 #e4edf8, stop:1 #ccdcf0); }
QLabel#appName { font-weight: bold; font-size: 13pt; color: #1e3287; }
QLabel#appTagline { color: #4b5e80; }
QListWidget#nav { background: transparent; border: none; outline: 0; padding: 4px 8px; }
QListWidget#nav::item { padding: 6px 8px; margin: 1px 0; border: 1px solid transparent; border-radius: 3px; color: #1e3287; }
QListWidget#nav::item:hover { border-color: #b8d6fb; color: #0066cc; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fafcfe, stop:1 #e8f3fd); }
QListWidget#nav::item:selected { border-color: #84acdd; color: #000000; font-weight: bold;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ebf4fd, stop:1 #c1dcfc); }

/* ---------- text ---------- */
QLabel[role="title"] { color: #003399; font-weight: normal; }
QLabel[role="muted"] { color: #5a5a5a; }
QLabel[role="section"] { color: #1e3287; font-weight: normal; font-size: 11pt; }
QLabel[role="badge"] { color: #4c607a; background: transparent; border: none; padding: 0 8px 0 0; }
QFrame[role="separator"] { border: none; min-height: 1px; max-height: 1px; background: #e3e8ef; }

/* ---------- surfaces ---------- */
QFrame#hero { border: none; border-bottom: 1px solid #d5dfe5; border-radius: 0;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ffffff, stop:0.7 #f3f8fd, stop:1 #e6eff9); }
QWidget#footer, QWidget#dialogFooter { background: #f0f0f0; border-top: 1px solid #dfdfdf; }
QScrollArea { background: transparent; border: none; }
QWidget#scrollContent { background: transparent; }
QGroupBox { border: 1px solid #d5dfe5; border-radius: 3px; margin-top: 22px; padding: 12px 10px 10px 10px; background: #ffffff; }
QGroupBox::title { subcontrol-origin: margin; left: 8px; top: 2px; color: #1e3287; }

/* ---------- buttons ---------- */
QPushButton { color: #000000; border: 1px solid #707070; border-radius: 3px; padding: 4px 16px; min-height: 15px;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f2f2f2, stop:0.49 #ebebeb, stop:0.5 #dddddd, stop:1 #cfcfcf); }
QPushButton:hover { border-color: #3c7fb1;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #eaf6fd, stop:0.49 #d9f0fc, stop:0.5 #bee6fd, stop:1 #a7d9f5); }
QPushButton:pressed, QPushButton:checked { border-color: #2c628b;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #e5f4fc, stop:0.49 #c4e5f6, stop:0.5 #98d1ef, stop:1 #68b3db); }
QPushButton:default, QPushButton[role="primary"] { border-color: #3c7fb1;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f2f9fe, stop:0.49 #e4f2fb, stop:0.5 #cfe8f8, stop:1 #bfe0f5); }
QPushButton:default:hover, QPushButton[role="primary"]:hover { border-color: #3c7fb1;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #eaf6fd, stop:0.49 #d9f0fc, stop:0.5 #bee6fd, stop:1 #a7d9f5); }
QPushButton:disabled { color: #838383; border-color: #adb2b5; background: #f4f4f4; }
/* Welcome Center style items: flat until hovered */
QPushButton[role="tile"], QToolButton[role="themeCard"] { background: transparent; border: 1px solid transparent; border-radius: 3px; text-align: left; padding: 8px 10px; color: #000000; }
QPushButton[role="tile"]:hover, QToolButton[role="themeCard"]:hover { border-color: #b8d6fb;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fafbfd, stop:1 #ebf3fd); }
QPushButton[role="tile"]:pressed, QToolButton[role="themeCard"]:checked { border-color: #84acdd;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f1f8fd, stop:1 #d5effc); }
QToolButton[role="themeCard"] { padding: 6px; }
QPushButton[role="link"] { background: transparent; border: 1px solid transparent; color: #0066cc; text-align: left; padding: 3px 6px; }
QPushButton[role="link"]:hover { color: #3399ff; text-decoration: underline; border-color: transparent; background: transparent; }

/* ---------- inputs ---------- */
QLineEdit, QPlainTextEdit, QTextEdit { background: #ffffff; padding: 3px 5px; border-radius: 2px;
  border: 1px solid #dbdfe6; border-top-color: #abadb3; border-bottom-color: #e3e9ef;
  selection-background-color: #3399ff; selection-color: #ffffff; }
QLineEdit:hover, QLineEdit:focus, QPlainTextEdit:focus { border-color: #a4c9e3; border-top-color: #3d7bad; border-bottom-color: #b7d9ed; }
QComboBox { color: #000000; border: 1px solid #707070; border-radius: 3px; padding: 3px 22px 3px 7px; min-height: 15px;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f2f2f2, stop:0.49 #ebebeb, stop:0.5 #dddddd, stop:1 #cfcfcf); }
QComboBox:hover, QComboBox:on { border-color: #3c7fb1;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #eaf6fd, stop:0.49 #d9f0fc, stop:0.5 #bee6fd, stop:1 #a7d9f5); }
QComboBox::drop-down { border: none; width: 18px; subcontrol-origin: padding; subcontrol-position: center right; }
QComboBox::down-arrow { image: url(@arrowDown); width: 8px; height: 6px; }
QComboBox QAbstractItemView { background: #ffffff; border: 1px solid #646464; outline: 0;
  selection-background-color: #3399ff; selection-color: #ffffff; }

/* ---------- check boxes ---------- */
QCheckBox { spacing: 6px; }
QCheckBox::indicator, QTreeView::indicator { width: 13px; height: 13px; image: url(@checkOff); }
QCheckBox::indicator:hover, QTreeView::indicator:hover { image: url(@checkOffHover); }
QCheckBox::indicator:checked, QTreeView::indicator:checked { image: url(@checkOn); }
QCheckBox::indicator:checked:hover, QTreeView::indicator:checked:hover { image: url(@checkOnHover); }
QCheckBox::indicator:disabled, QTreeView::indicator:disabled { image: url(@checkOffDisabled); }
QCheckBox::indicator:checked:disabled, QTreeView::indicator:checked:disabled { image: url(@checkOnDisabled); }

/* ---------- lists & trees ---------- */
QTreeView, QListView { border: 1px solid #828790; background: #ffffff; alternate-background-color: #ffffff; outline: 0; }
QTreeView::item { padding: 3px 1px; border: 1px solid transparent; border-radius: 2px; }
QTreeView::item:hover { border-color: #b8d6fb; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fafbfd, stop:1 #ebf3fd); }
QTreeView::item:selected { border-color: #84acdd; color: #000000; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f1f8fd, stop:1 #d5effc); }
QTreeView::branch { background: transparent; }
QTreeView::branch:has-children:closed { image: url(@branchClosed); }
QTreeView::branch:has-children:closed:hover { image: url(@branchClosedHover); }
QTreeView::branch:has-children:open { image: url(@branchOpen); }
QTreeView::branch:has-children:open:hover { image: url(@branchOpenHover); }
QHeaderView { background: #ffffff; border: none; }
QHeaderView::section { border: none; border-right: 1px solid #e5e5e5; border-bottom: 1px solid #d5d5d5; padding: 4px 6px; color: #4c607a;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ffffff, stop:1 #f2f4f7); }
QHeaderView::section:hover { border-right-color: #c1dcf2;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #e3f7ff, stop:1 #bde6fd); }

/* ---------- scroll bars ---------- */
QScrollBar:vertical { width: 17px; margin: 17px 0 17px 0; border: none;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #e5e5e5, stop:0.2 #f2f2f2, stop:1 #f4f4f4); }
QScrollBar:horizontal { height: 17px; margin: 0 17px 0 17px; border: none;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #e5e5e5, stop:0.2 #f2f2f2, stop:1 #f4f4f4); }
QScrollBar::handle:vertical { min-height: 24px; margin: 0 1px; border: 1px solid #959595; border-radius: 2px;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #f3f3f3, stop:0.45 #e8e8e8, stop:0.46 #d6d6d6, stop:1 #bcbcbc); }
QScrollBar::handle:horizontal { min-width: 24px; margin: 1px 0; border: 1px solid #959595; border-radius: 2px;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f3f3f3, stop:0.45 #e8e8e8, stop:0.46 #d6d6d6, stop:1 #bcbcbc); }
QScrollBar::handle:vertical:hover { border-color: #3c7fb1;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #e3f4fc, stop:0.45 #cfeafa, stop:0.46 #a9dbf6, stop:1 #8ccbee); }
QScrollBar::handle:horizontal:hover { border-color: #3c7fb1;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #e3f4fc, stop:0.45 #cfeafa, stop:0.46 #a9dbf6, stop:1 #8ccbee); }
QScrollBar::add-line, QScrollBar::sub-line { border: 1px solid transparent; border-radius: 2px; background: transparent; subcontrol-origin: margin; }
QScrollBar::add-line:vertical { height: 16px; subcontrol-position: bottom; }
QScrollBar::sub-line:vertical { height: 16px; subcontrol-position: top; }
QScrollBar::add-line:horizontal { width: 16px; subcontrol-position: right; }
QScrollBar::sub-line:horizontal { width: 16px; subcontrol-position: left; }
QScrollBar::add-line:hover, QScrollBar::sub-line:hover { border-color: #3c7fb1;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #eaf6fd, stop:0.5 #bee6fd, stop:1 #a7d9f5); }
QScrollBar::up-arrow { image: url(@arrowUp); width: 8px; height: 6px; }
QScrollBar::down-arrow { image: url(@arrowDown); width: 8px; height: 6px; }
QScrollBar::left-arrow { image: url(@arrowLeft); width: 6px; height: 8px; }
QScrollBar::right-arrow { image: url(@arrowRight); width: 6px; height: 8px; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }

/* ---------- progress ---------- */
QProgressBar { border: 1px solid #b2b2b2; border-radius: 3px; max-height: 15px; text-align: center;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f5f5f5, stop:0.5 #e6e6e6, stop:0.51 #dadada, stop:1 #e9e9e9); }
QProgressBar::chunk { border-radius: 2px;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #b5f3b0, stop:0.45 #5edc5e, stop:0.5 #06b025, stop:1 #39c74a); }
)QSS");

    const QColor arrow(0x26, 0x26, 0x26);
    qApp->setStyleSheet(fill(qss, {
        {QStringLiteral("@checkOffHover"), vistaCheckBox(false, VistaState::Hover)},
        {QStringLiteral("@checkOffDisabled"), vistaCheckBox(false, VistaState::Disabled)},
        {QStringLiteral("@checkOff"), vistaCheckBox(false, VistaState::Normal)},
        {QStringLiteral("@checkOnHover"), vistaCheckBox(true, VistaState::Hover)},
        {QStringLiteral("@checkOnDisabled"), vistaCheckBox(true, VistaState::Disabled)},
        {QStringLiteral("@checkOn"), vistaCheckBox(true, VistaState::Normal)},
        {QStringLiteral("@branchClosedHover"), vistaBranch(false, true)},
        {QStringLiteral("@branchClosed"), vistaBranch(false, false)},
        {QStringLiteral("@branchOpenHover"), vistaBranch(true, true)},
        {QStringLiteral("@branchOpen"), vistaBranch(true, false)},
        {QStringLiteral("@arrowUp"), vistaArrow(QStringLiteral("up"), arrow)},
        {QStringLiteral("@arrowDown"), vistaArrow(QStringLiteral("down"), arrow)},
        {QStringLiteral("@arrowLeft"), vistaArrow(QStringLiteral("left"), arrow)},
        {QStringLiteral("@arrowRight"), vistaArrow(QStringLiteral("right"), arrow)},
    }));
    adjustIconTheme(false);
}

// =============================================================== WIN 9x ==
void applyClassic()
{
    QStyle *style = QStyleFactory::create(QStringLiteral("Windows"));
    QApplication::setStyle(style ? style : QStyleFactory::create(QStringLiteral("Fusion")));

    const QColor face(0xc0, 0xc0, 0xc0);
    QPalette p(face);
    setAll(p, QPalette::Window, face);
    setAll(p, QPalette::WindowText, Qt::black);
    setAll(p, QPalette::Base, Qt::white);
    setAll(p, QPalette::AlternateBase, Qt::white);
    setAll(p, QPalette::Text, Qt::black);
    setAll(p, QPalette::Button, face);
    setAll(p, QPalette::ButtonText, Qt::black);
    setAll(p, QPalette::Light, Qt::white);
    setAll(p, QPalette::Midlight, QColor(0xdf, 0xdf, 0xdf));
    setAll(p, QPalette::Mid, QColor(0xa0, 0xa0, 0xa0));
    setAll(p, QPalette::Dark, QColor(0x80, 0x80, 0x80));
    setAll(p, QPalette::Shadow, Qt::black);
    setAll(p, QPalette::Highlight, QColor(0x00, 0x00, 0x80));
    setAll(p, QPalette::HighlightedText, Qt::white);
    setAll(p, QPalette::Link, QColor(0x00, 0x00, 0xff));
    setAll(p, QPalette::ToolTipBase, QColor(0xff, 0xff, 0xe1));
    setAll(p, QPalette::ToolTipText, Qt::black);
    setAll(p, QPalette::PlaceholderText, QColor(0x80, 0x80, 0x80));
    p.setColor(QPalette::Disabled, QPalette::WindowText, QColor(0x80, 0x80, 0x80));
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(0x80, 0x80, 0x80));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x80, 0x80, 0x80));
    QApplication::setPalette(p);

    // Mostly native: QWindowsStyle already draws the classic 3D bevels.
    qApp->setStyleSheet(QString::fromUtf8(R"QSS(
QLabel[role="title"] { color: #ffffff; font-weight: bold; padding: 3px 6px;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #000080, stop:1 #1084d0); }
QLabel[role="section"] { color: #000080; font-weight: bold; }
QLabel[role="muted"] { color: #404040; }
QLabel[role="badge"] { color: #000000; background: #ffffe1; border: 1px solid #000000; padding: 1px 5px; }
QLabel#appName { font-weight: bold; }
QPushButton[role="tile"] { text-align: left; padding: 8px 12px; }
QPushButton[role="link"] { text-align: left; padding: 4px 10px; }
QProgressBar { border: 1px solid #808080; background: #ffffff; max-height: 18px; text-align: center; color: #000000; }
QProgressBar::chunk { background: #000080; width: 9px; margin: 1px; }
)QSS"));
    adjustIconTheme(false);
}

} // namespace

const QList<Accent> &accents()
{
    static const QList<Accent> list = {
        {QStringLiteral("lavender"), QT_TRANSLATE_NOOP("Theme", "Lavender"), QColor(0xa7, 0x8b, 0xfa)},
        {QStringLiteral("amethyst"), QT_TRANSLATE_NOOP("Theme", "Amethyst"), QColor(0x8b, 0x5c, 0xf6)},
        {QStringLiteral("violet"), QT_TRANSLATE_NOOP("Theme", "Violet"), QColor(0x7c, 0x3a, 0xed)},
        {QStringLiteral("grape"), QT_TRANSLATE_NOOP("Theme", "Grape"), QColor(0x5b, 0x21, 0xb6)},
        {QStringLiteral("orchid"), QT_TRANSLATE_NOOP("Theme", "Orchid"), QColor(0xa8, 0x55, 0xf7)},
        {QStringLiteral("fuchsia"), QT_TRANSLATE_NOOP("Theme", "Fuchsia"), QColor(0xc0, 0x26, 0xd3)},
    };
    return list;
}

QString defaultAccentId()
{
    return QStringLiteral("amethyst");
}

QColor accentColor(const QString &id)
{
    for (const Accent &a : accents())
        if (a.id == id)
            return a.color;
    return accents().at(1).color;
}

QString kindKey(Kind kind)
{
    switch (kind) {
    case Kind::Modern: return QStringLiteral("modern");
    case Kind::Vista: return QStringLiteral("vista");
    case Kind::Classic: return QStringLiteral("classic");
    }
    return QStringLiteral("modern");
}

Kind kindFromKey(const QString &key)
{
    if (key == QLatin1String("vista"))
        return Kind::Vista;
    if (key == QLatin1String("classic"))
        return Kind::Classic;
    return Kind::Modern;
}

Settings Settings::load()
{
    QSettings st;
    Settings s;
    s.kind = kindFromKey(st.value(QStringLiteral("theme/kind"), QStringLiteral("modern")).toString());
    const QString mode = st.value(QStringLiteral("theme/mode")).toString();
    if (mode.isEmpty()) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        s.mode = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? Mode::Dark : Mode::Light;
#else
        const QColor window = QGuiApplication::palette().color(QPalette::Window);
        s.mode = window.lightness() < 128 ? Mode::Dark : Mode::Light;
#endif
    }
    else
        s.mode = mode == QLatin1String("dark") ? Mode::Dark : Mode::Light;
    s.accent = st.value(QStringLiteral("theme/accent"), defaultAccentId()).toString();
    return s;
}

void Settings::save() const
{
    QSettings st;
    st.setValue(QStringLiteral("theme/kind"), kindKey(kind));
    st.setValue(QStringLiteral("theme/mode"), mode == Mode::Dark ? QStringLiteral("dark") : QStringLiteral("light"));
    st.setValue(QStringLiteral("theme/accent"), accent);
}

void apply(const Settings &settings)
{
    if (!g_fontSaved) {
        g_originalFont = QApplication::font();
        g_fontSaved = true;
    }
    QApplication::setFont(g_originalFont); // themes may swap the family (Vista)
    g_current = settings;
    switch (settings.kind) {
    case Kind::Modern: applyModern(settings); break;
    case Kind::Vista: applyVista(); break;
    case Kind::Classic: applyClassic(); break;
    }
    // Style sheets cannot change letter case: section headings are upper case only in Modern.
    for (QWidget *w : QApplication::allWidgets())
        if (w->property("role").toString() == QLatin1String("section"))
            if (auto *label = qobject_cast<QLabel *>(w)) {
                QFont f = label->font();
                f.setCapitalization(sectionCapitalization());
                label->setFont(f);
            }
    Q_EMIT Notifier::instance()->changed();
}

QFont::Capitalization sectionCapitalization()
{
    return g_current.kind == Kind::Modern ? QFont::AllUppercase : QFont::MixedCase;
}

const Settings &current()
{
    return g_current;
}

Notifier *Notifier::instance()
{
    static Notifier n;
    return &n;
}

}
