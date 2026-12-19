#pragma once

#include "core/appcatalog.h"
#include "core/step.h"

#include <QList>
#include <QWidget>

#include <functional>

struct AppContext;
class QLabel;
class QPushButton;

class FixesPage : public QWidget
{
    Q_OBJECT
public:
    explicit FixesPage(AppContext &ctx, QWidget *parent = nullptr);

    void runAction(const QString &id);

private:
    struct Action {
        QString id;
        QString section;
        QString title;
        QString description;
        QStringList icons;
        bool confirm = false;
        std::function<StepList()> build; // empty result => unsupported
        QPushButton *button = nullptr;
        QLabel *iconLabel = nullptr;
    };

    void defineActions();
    StepList gamingSteps();
    void refreshIcons();

    AppContext &m_ctx;
    AppCatalog m_catalog;
    QList<Action> m_actions;
};
