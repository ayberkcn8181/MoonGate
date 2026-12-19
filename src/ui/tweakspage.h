#pragma once

#include <QHash>
#include <QList>
#include <QStringList>
#include <QWidget>

struct AppContext;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;

class TweaksPage : public QWidget
{
    Q_OBJECT
public:
    explicit TweaksPage(AppContext &ctx, QWidget *parent = nullptr);

    void refresh();

private:
    struct Tweak {
        QString id;
        QString title;
        QString description;
        QString service;      // resolved for this system
        QStringList packages; // resolved for this system
        bool user = false;
        bool exists = false;
        QCheckBox *check = nullptr;
        QLabel *state = nullptr;
    };

    void buildTweaks();
    QWidget *buildServicesBox();
    QWidget *buildDnsBox();
    void toggle(Tweak &tweak, bool enable);
    void applyDns();
    QString activeDns() const;

    AppContext &m_ctx;
    QList<Tweak> m_tweaks;
    QComboBox *m_dns = nullptr;
    QPushButton *m_dnsApply = nullptr;
    QLabel *m_dnsState = nullptr;
};
