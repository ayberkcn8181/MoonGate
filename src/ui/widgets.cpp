#include "widgets.h"
#include "theme.h"

#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QVariant>

namespace Ui {

void setRole(QWidget *widget, const char *role)
{
    widget->setProperty("role", QString::fromLatin1(role));
}

QLabel *titleLabel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    QFont f = l->font();
    f.setPointSizeF(f.pointSizeF() * 1.7);
    l->setFont(f);
    l->setWordWrap(true);
    setRole(l, "title");
    return l;
}

QLabel *sectionLabel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    QFont f = l->font();
    f.setCapitalization(Theme::sectionCapitalization());
    f.setPointSizeF(f.pointSizeF() * 0.85);
    f.setLetterSpacing(QFont::PercentageSpacing, 110);
    l->setFont(f);
    setRole(l, "section");
    return l;
}

QLabel *mutedLabel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setWordWrap(true);
    setRole(l, "muted");
    return l;
}

QFrame *separator(QWidget *parent)
{
    auto *f = new QFrame(parent);
    f->setFrameShape(QFrame::HLine);
    f->setFrameShadow(QFrame::Sunken);
    setRole(f, "separator");
    return f;
}

QWidget *scrollPage(QWidget *page, QScrollArea **areaOut)
{
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    auto *scroll = new QScrollArea(page);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("scrollContent"));
    scroll->setWidget(content);
    outer->addWidget(scroll, 1);
    if (areaOut)
        *areaOut = scroll;
    return content;
}

QIcon themeIcon(const QStringList &names)
{
    for (const QString &n : names) {
        if (n.isEmpty())
            continue;
        if (QIcon::hasThemeIcon(n))
            return QIcon::fromTheme(n);
    }
    return QIcon(QStringLiteral(":/icons/proje003.svg"));
}

}
