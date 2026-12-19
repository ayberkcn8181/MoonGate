#pragma once

#include <QWidget>

struct AppContext;

class HomePage : public QWidget
{
    Q_OBJECT
public:
    explicit HomePage(AppContext &ctx, QWidget *parent = nullptr);

Q_SIGNALS:
    void navigate(int page);
    void updateRequested();
    void aboutRequested();

private:
    struct Link {
        QString type;
        QString url;
    };
    QList<Link> collectLinks() const;
    QString linkLabel(const QString &type) const;
    QWidget *buildHero();
    QWidget *buildLinks();
    QWidget *buildActions();
    QWidget *buildFooter();

    AppContext &m_ctx;
};
