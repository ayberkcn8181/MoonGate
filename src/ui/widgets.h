#pragma once

#include <QString>
#include <QStringList>

class QLabel;
class QWidget;
class QFrame;
class QIcon;
class QScrollArea;

namespace Ui {

// Tags a widget with a semantic role that themes style (see theme.cpp).
void setRole(QWidget *widget, const char *role);

QLabel *titleLabel(const QString &text, QWidget *parent = nullptr);
QLabel *sectionLabel(const QString &text, QWidget *parent = nullptr);
QLabel *mutedLabel(const QString &text, QWidget *parent = nullptr);
QFrame *separator(QWidget *parent = nullptr);
// A scroll area whose content widget is transparent; returns the content widget.
QWidget *scrollPage(QWidget *page, QScrollArea **areaOut = nullptr);
// Theme icon with fallbacks; never returns a null icon.
QIcon themeIcon(const QStringList &names);

}
