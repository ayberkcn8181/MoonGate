#pragma once

#include "theme.h"

#include <QList>
#include <QWidget>

class QButtonGroup;
class QLabel;
class QPushButton;
class QToolButton;

class SettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);

private:
    QWidget *buildAppearance();
    QWidget *buildLanguage();
    void select(const Theme::Settings &settings);
    void syncControls();
    void updatePreviews();
    void changeLanguage(const QString &code);

    QList<QToolButton *> m_themeCards;
    QList<QToolButton *> m_swatches;
    QPushButton *m_light = nullptr;
    QPushButton *m_dark = nullptr;
    QLabel *m_modeHint = nullptr;
    QLabel *m_accentName = nullptr;
    QWidget *m_modernOptions = nullptr;
};
