#include "settingspage.h"
#include "widgets.h"

#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

const QSize previewSize(176, 110);

void bar(QPainter &p, qreal x, qreal y, qreal w, qreal h, const QColor &c, qreal r = 2)
{
    QPainterPath path;
    path.addRoundedRect(QRectF(x, y, w, h), r, r);
    p.fillPath(path, c);
}

// Classic 3D bevel: light top/left, dark bottom/right.
void bevel(QPainter &p, const QRectF &r, bool sunken)
{
    const QColor light = sunken ? QColor(0x80, 0x80, 0x80) : Qt::white;
    const QColor dark = sunken ? Qt::white : QColor(0x40, 0x40, 0x40);
    p.setPen(light);
    p.drawLine(r.topLeft(), r.topRight());
    p.drawLine(r.topLeft(), r.bottomLeft());
    p.setPen(dark);
    p.drawLine(r.bottomLeft(), r.bottomRight());
    p.drawLine(r.topRight(), r.bottomRight());
}

QPixmap paintPreview(Theme::Kind kind, Theme::Mode mode, const QColor &accent, qreal dpr)
{
    QPixmap pm(previewSize * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal W = previewSize.width(), H = previewSize.height();

    switch (kind) {
    case Theme::Kind::Modern: {
        const bool dark = mode == Theme::Mode::Dark;
        const QColor bg = dark ? QColor(0x15, 0x13, 0x1c) : QColor(0xf6, 0xf5, 0xfa);
        const QColor side = dark ? QColor(0x1b, 0x18, 0x24) : QColor(0xee, 0xec, 0xf6);
        const QColor card = dark ? QColor(0x20, 0x1d, 0x2a) : Qt::white;
        const QColor line = dark ? QColor(0x3d, 0x38, 0x4d) : QColor(0xd9, 0xd5, 0xe6);
        const QColor soft = QColor::fromRgbF(accent.redF() * 0.25 + card.redF() * 0.75, accent.greenF() * 0.25 + card.greenF() * 0.75,
                                             accent.blueF() * 0.25 + card.blueF() * 0.75);
        QPainterPath win;
        win.addRoundedRect(QRectF(1, 1, W - 2, H - 2), 12, 12);
        p.fillPath(win, bg);
        p.save();
        p.setClipPath(win);
        p.fillRect(QRectF(0, 0, 48, H), side);
        p.restore();
        bar(p, 8, 12, 32, 9, soft, 4.5);
        for (int i = 0; i < 3; ++i)
            bar(p, 10, 30 + i * 14, 26, 5, line, 2.5);
        bar(p, 58, 12, 70, 9, dark ? QColor(0xec, 0xe9, 0xf4) : QColor(0x1d, 0x1b, 0x26), 3);
        QPainterPath c;
        c.addRoundedRect(QRectF(58, 30, W - 68, 66), 9, 9);
        p.fillPath(c, card);
        p.setPen(QPen(line, 1));
        p.drawPath(c);
        bar(p, 68, 42, 60, 5, line, 2.5);
        bar(p, 68, 54, 80, 5, line, 2.5);
        bar(p, W - 56, 74, 38, 14, accent, 7);
        p.setPen(QPen(line, 1));
        p.setBrush(Qt::NoBrush);
        p.drawPath(win);
        break;
    }
    case Theme::Kind::Vista: {
        QLinearGradient sky(0, 0, 0, H);
        sky.setColorAt(0, QColor(0x2b, 0x5d, 0x8c));
        sky.setColorAt(1, QColor(0x6e, 0xb2, 0xc9));
        p.fillRect(QRectF(0, 0, W, H), sky);
        const QRectF frame(8, 6, W - 16, H - 12);
        QLinearGradient glass(0, frame.top(), 0, frame.top() + 22);
        glass.setColorAt(0, QColor(0xc6, 0xdc, 0xf2));
        glass.setColorAt(0.5, QColor(0x8f, 0xb4, 0xdc));
        glass.setColorAt(1, QColor(0x6d, 0x9a, 0xcb));
        QPainterPath fp;
        fp.addRoundedRect(frame, 6, 6);
        p.fillPath(fp, glass);
        p.setPen(QColor(0x2c, 0x4a, 0x6e));
        p.drawPath(fp);
        bar(p, frame.right() - 22, frame.top() + 3, 18, 10, QColor(0xc8, 0x4b, 0x3a), 3); // close button
        const QRectF client(frame.left() + 5, frame.top() + 18, frame.width() - 10, frame.height() - 23);
        p.fillRect(client, Qt::white);
        QLinearGradient pane(0, client.top(), 0, client.bottom());
        pane.setColorAt(0, QColor(0xf1, 0xf6, 0xfc));
        pane.setColorAt(1, QColor(0xcb, 0xdc, 0xef));
        p.fillRect(QRectF(client.left(), client.top(), 40, client.height()), pane);
        bar(p, client.left() + 4, client.top() + 6, 32, 9, QColor(0xc1, 0xdc, 0xfc), 2);
        bar(p, client.left() + 50, client.top() + 8, 70, 7, QColor(0x00, 0x33, 0x99), 2);
        bar(p, client.left() + 50, client.top() + 22, 90, 4, QColor(0xb0, 0xb0, 0xb0), 2);
        QLinearGradient btn(0, client.bottom() - 22, 0, client.bottom() - 8);
        btn.setColorAt(0, QColor(0xf2, 0xf2, 0xf2));
        btn.setColorAt(0.5, QColor(0xdd, 0xdd, 0xdd));
        btn.setColorAt(1, QColor(0xcf, 0xcf, 0xcf));
        QPainterPath bp;
        bp.addRoundedRect(QRectF(client.right() - 44, client.bottom() - 22, 38, 14), 3, 3);
        p.fillPath(bp, btn);
        p.setPen(QColor(0x70, 0x70, 0x70));
        p.drawPath(bp);
        QLinearGradient green(0, 0, 0, 8);
        green.setColorAt(0, QColor(0x7b, 0xe2, 0x83));
        green.setColorAt(1, QColor(0x06, 0xb0, 0x25));
        p.fillRect(QRectF(client.left() + 50, client.bottom() - 20, 50, 7), green);
        break;
    }
    case Theme::Kind::Classic: {
        p.setRenderHint(QPainter::Antialiasing, false);
        p.fillRect(QRectF(0, 0, W, H), QColor(0x00, 0x80, 0x80));
        const QRectF win(10, 8, W - 21, H - 17);
        p.fillRect(win, QColor(0xc0, 0xc0, 0xc0));
        bevel(p, win, false);
        QLinearGradient title(win.left(), 0, win.right(), 0);
        title.setColorAt(0, QColor(0x00, 0x00, 0x80));
        title.setColorAt(1, QColor(0x10, 0x84, 0xd0));
        p.fillRect(QRectF(win.left() + 3, win.top() + 3, win.width() - 6, 12), title);
        const QRectF close(win.right() - 15, win.top() + 5, 10, 8);
        p.fillRect(close, QColor(0xc0, 0xc0, 0xc0));
        bevel(p, close, false);
        const QRectF list(win.left() + 7, win.top() + 22, 50, win.height() - 30);
        p.fillRect(list, Qt::white);
        bevel(p, list, true);
        p.fillRect(QRectF(list.left() + 3, list.top() + 4, list.width() - 6, 8), QColor(0x00, 0x00, 0x80));
        for (int i = 0; i < 3; ++i)
            p.fillRect(QRectF(list.left() + 4, list.top() + 18 + i * 12, 34, 4), QColor(0x40, 0x40, 0x40));
        p.fillRect(QRectF(win.left() + 66, win.top() + 24, 80, 5), Qt::black);
        p.fillRect(QRectF(win.left() + 66, win.top() + 34, 64, 4), QColor(0x40, 0x40, 0x40));
        const QRectF btn(win.right() - 52, win.bottom() - 22, 44, 15);
        bevel(p, btn, false);
        break;
    }
    }
    return pm;
}

}

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
    QWidget *content = Ui::scrollPage(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);
    layout->addWidget(Ui::titleLabel(tr("Settings"), content));
    layout->addWidget(Ui::mutedLabel(tr("Personalize how the application looks and which language it uses."), content));
    layout->addWidget(buildAppearance());
    layout->addWidget(buildLanguage());
    layout->addStretch();

    syncControls();
    connect(Theme::Notifier::instance(), &Theme::Notifier::changed, this, &SettingsPage::syncControls);
}

QWidget *SettingsPage::buildAppearance()
{
    auto *box = new QGroupBox(tr("Appearance"), this);
    auto *layout = new QVBoxLayout(box);
    layout->setSpacing(10);

    layout->addWidget(Ui::sectionLabel(tr("Theme"), box));
    auto *cards = new QHBoxLayout;
    cards->setSpacing(12);
    const QList<QPair<Theme::Kind, QString>> kinds = {
        {Theme::Kind::Modern, tr("Modern")},
        {Theme::Kind::Vista, tr("Windows Vista")},
        {Theme::Kind::Classic, tr("Windows 9x")},
    };
    auto *group = new QButtonGroup(this);
    for (const auto &[kind, name] : kinds) {
        auto *b = new QToolButton(box);
        Ui::setRole(b, "themeCard");
        b->setText(name);
        b->setCheckable(true);
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setIconSize(previewSize);
        b->setProperty("kind", static_cast<int>(kind));
        b->setCursor(Qt::PointingHandCursor);
        group->addButton(b);
        cards->addWidget(b);
        m_themeCards << b;
        connect(b, &QToolButton::clicked, this, [this, kind] {
            Theme::Settings s = Theme::current();
            s.kind = kind;
            select(s);
        });
    }
    cards->addStretch();
    layout->addLayout(cards);

    m_modeHint = Ui::mutedLabel(tr("Color mode and accent color are available with the Modern theme."), box);
    layout->addWidget(m_modeHint);

    m_modernOptions = new QWidget(box);
    auto *grid = new QGridLayout(m_modernOptions);
    grid->setContentsMargins(0, 6, 0, 0);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(12);

    grid->addWidget(Ui::sectionLabel(tr("Color mode"), m_modernOptions), 0, 0, 1, 2);
    auto *modes = new QHBoxLayout;
    modes->setSpacing(6);
    m_light = new QPushButton(Ui::themeIcon({QStringLiteral("weather-clear"), QStringLiteral("brightness-high")}), tr("Light"), m_modernOptions);
    m_dark = new QPushButton(Ui::themeIcon({QStringLiteral("weather-clear-night"), QStringLiteral("brightness-low")}), tr("Dark"), m_modernOptions);
    auto *modeGroup = new QButtonGroup(this);
    for (QPushButton *b : {m_light, m_dark}) {
        Ui::setRole(b, "segment");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        modeGroup->addButton(b);
        modes->addWidget(b);
    }
    modes->addStretch();
    grid->addLayout(modes, 1, 0, 1, 2);
    connect(m_light, &QPushButton::clicked, this, [this] {
        Theme::Settings s = Theme::current();
        s.mode = Theme::Mode::Light;
        select(s);
    });
    connect(m_dark, &QPushButton::clicked, this, [this] {
        Theme::Settings s = Theme::current();
        s.mode = Theme::Mode::Dark;
        select(s);
    });

    grid->addWidget(Ui::sectionLabel(tr("Accent color"), m_modernOptions), 2, 0, 1, 2);
    auto *swatches = new QHBoxLayout;
    swatches->setSpacing(10);
    auto *swatchGroup = new QButtonGroup(this);
    for (const Theme::Accent &a : Theme::accents()) {
        auto *b = new QToolButton(m_modernOptions);
        b->setCheckable(true);
        b->setFixedSize(36, 36);
        b->setIconSize(QSize(18, 18));
        b->setCursor(Qt::PointingHandCursor);
        b->setToolTip(QCoreApplication::translate("Theme", a.name));
        b->setProperty("accent", a.id);
        const QString c = a.color.name();
        b->setStyleSheet(QStringLiteral("QToolButton { background: %1; border: 2px solid %1; border-radius: 18px; }"
                                        "QToolButton:hover { border: 2px solid palette(text); }"
                                        "QToolButton:checked { border: 3px solid palette(text); }")
                             .arg(c));
        swatchGroup->addButton(b);
        swatches->addWidget(b);
        m_swatches << b;
        const QString id = a.id;
        connect(b, &QToolButton::clicked, this, [this, id] {
            Theme::Settings s = Theme::current();
            s.accent = id;
            select(s);
        });
    }
    m_accentName = new QLabel(m_modernOptions);
    Ui::setRole(m_accentName, "badge");
    swatches->addSpacing(8);
    swatches->addWidget(m_accentName);
    swatches->addStretch();
    grid->addLayout(swatches, 3, 0, 1, 2);
    layout->addWidget(m_modernOptions);
    return box;
}

QWidget *SettingsPage::buildLanguage()
{
    auto *box = new QGroupBox(tr("Language"), this);
    auto *row = new QHBoxLayout(box);
    auto *text = Ui::mutedLabel(tr("Interface language. \"Automatic\" follows your system language."), box);
    auto *lang = new QComboBox(box);
    lang->addItem(tr("Automatic"), QStringLiteral("auto"));
    lang->addItem(QStringLiteral("English"), QStringLiteral("en"));
    lang->addItem(QStringLiteral("Türkçe"), QStringLiteral("tr"));
    lang->setMinimumWidth(180);
    const QString current = QSettings().value(QStringLiteral("language"), QStringLiteral("auto")).toString();
    lang->setCurrentIndex(qMax(0, lang->findData(current)));
    connect(lang, &QComboBox::activated, this, [this, lang](int) { changeLanguage(lang->currentData().toString()); });
    row->addWidget(text, 1);
    row->addWidget(lang);
    return box;
}

void SettingsPage::select(const Theme::Settings &settings)
{
    settings.save();
    Theme::apply(settings); // emits changed() -> syncControls()
}

void SettingsPage::syncControls()
{
    const Theme::Settings &s = Theme::current();
    for (QToolButton *b : m_themeCards)
        b->setChecked(b->property("kind").toInt() == static_cast<int>(s.kind));
    m_light->setChecked(s.mode == Theme::Mode::Light);
    m_dark->setChecked(s.mode == Theme::Mode::Dark);

    const QIcon check(QStringLiteral(":/icons/check.svg"));
    for (QToolButton *b : m_swatches) {
        const bool on = b->property("accent").toString() == s.accent;
        b->setChecked(on);
        b->setIcon(on ? check : QIcon());
    }
    for (const Theme::Accent &a : Theme::accents())
        if (a.id == s.accent)
            m_accentName->setText(QCoreApplication::translate("Theme", a.name));

    const bool modern = s.kind == Theme::Kind::Modern;
    m_modernOptions->setVisible(modern);
    m_modeHint->setVisible(!modern);
    updatePreviews();
}

void SettingsPage::updatePreviews()
{
    const Theme::Settings &s = Theme::current();
    const qreal dpr = devicePixelRatioF();
    for (QToolButton *b : m_themeCards) {
        const auto kind = static_cast<Theme::Kind>(b->property("kind").toInt());
        b->setIcon(QIcon(paintPreview(kind, s.mode, Theme::accentColor(s.accent), dpr)));
    }
}

void SettingsPage::changeLanguage(const QString &code)
{
    QSettings settings;
    if (settings.value(QStringLiteral("language"), QStringLiteral("auto")).toString() == code)
        return;
    settings.setValue(QStringLiteral("language"), code);
    settings.sync();
    const auto answer = QMessageBox::question(this, tr("Language"),
                                              tr("The language will change after restarting the application. Restart now?"));
    if (answer == QMessageBox::Yes) {
        QProcess::startDetached(QApplication::applicationFilePath(), {});
        QApplication::quit();
    }
}
