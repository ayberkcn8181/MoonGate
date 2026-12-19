#include "fixespage.h"
#include "core/appcontext.h"
#include "core/flatpak.h"
#include "core/installer.h"
#include "core/shell.h"
#include "rundialog.h"
#include "theme.h"
#include "widgets.h"

#include <QApplication>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {

StepList rootStep(const QString &title, const QString &script)
{
    if (script.isEmpty())
        return {};
    return {Step{title, script, true}};
}

QString ifFlatpak(const QString &script)
{
    return QStringLiteral("if command -v flatpak >/dev/null 2>&1; then\n") + script + QStringLiteral("\nfi");
}

}

FixesPage::FixesPage(AppContext &ctx, QWidget *parent)
    : QWidget(parent)
    , m_ctx(ctx)
    , m_catalog(AppCatalog::load(ctx.language))
{
    defineActions();

    QWidget *content = Ui::scrollPage(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);
    layout->addWidget(Ui::titleLabel(tr("Fixes & maintenance"), content));
    layout->addWidget(Ui::mutedLabel(
        tr("Common maintenance tasks and fixes. Each action shows exactly what runs; you will be asked for your password."),
        content));

    QString currentSection;
    QGridLayout *grid = nullptr;
    int row = 0;
    for (Action &a : m_actions) {
        if (a.section != currentSection) {
            currentSection = a.section;
            auto *box = new QGroupBox(a.section, content);
            grid = new QGridLayout(box);
            grid->setColumnStretch(1, 1);
            grid->setHorizontalSpacing(14);
            grid->setVerticalSpacing(10);
            layout->addWidget(box);
            row = 0;
        } else {
            grid->addWidget(Ui::separator(content), row++, 0, 1, 3);
        }
        auto *icon = new QLabel(content);
        a.iconLabel = icon;
        auto *text = new QWidget(content);
        auto *textLayout = new QVBoxLayout(text);
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(2);
        auto *title = new QLabel(a.title, text);
        QFont tf = title->font();
        tf.setBold(true);
        title->setFont(tf);
        textLayout->addWidget(title);
        textLayout->addWidget(Ui::mutedLabel(a.description, text));
        a.button = new QPushButton(tr("Run"), content);
        a.button->setMinimumWidth(110);
        a.button->setCursor(Qt::PointingHandCursor);

        const bool supported = !a.build().isEmpty();
        a.button->setEnabled(supported);
        if (!supported)
            a.button->setToolTip(tr("Not supported on this system"));

        grid->addWidget(icon, row, 0, Qt::AlignVCenter);
        grid->addWidget(text, row, 1);
        grid->addWidget(a.button, row, 2, Qt::AlignVCenter);
        ++row;

        const QString id = a.id;
        connect(a.button, &QPushButton::clicked, this, [this, id] { runAction(id); });
    }
    layout->addStretch();

    refreshIcons();
    // Icon themes switch between light/dark variants with the color mode.
    connect(Theme::Notifier::instance(), &Theme::Notifier::changed, this, &FixesPage::refreshIcons);
}

void FixesPage::refreshIcons()
{
    for (const Action &a : m_actions)
        if (a.iconLabel)
            a.iconLabel->setPixmap(Ui::themeIcon(a.icons).pixmap(32, 32));
}

void FixesPage::defineActions()
{
    PackageManager *pm = m_ctx.pm.get();
    const QString pkgSection = tr("Packages");
    const QString flatSection = tr("Flatpak");
    const QString sysSection = tr("System");

    m_actions << Action{QStringLiteral("update"), pkgSection, tr("Update system"),
                        tr("Installs all available updates for system packages and Flatpak applications."),
                        {QStringLiteral("system-software-update")}, false, [this, pm] {
                            const QString s = pm->updateScript();
                            if (s.isEmpty())
                                return StepList{};
                            QString script = s + QLatin1Char('\n') + ifFlatpak(Flatpak::updateScript());
                            if (pm->needsReboot())
                                script += QLatin1Char('\n') + Shell::echo(tr("Reboot to start using the updated system."));
                            return rootStep(tr("Updating the system"), script);
                        }};
    m_actions << Action{QStringLiteral("refresh"), pkgSection, tr("Refresh mirrors and repositories"),
                        tr("Ranks the fastest mirrors when the distribution supports it and refreshes the package databases."),
                        {QStringLiteral("view-refresh")}, false,
                        [this, pm] { return rootStep(tr("Refreshing repositories"), pm->refreshScript()); }};
    m_actions << Action{QStringLiteral("lock"), pkgSection, tr("Remove package manager lock"),
                        tr("Fixes \"database is locked\" errors left behind by an interrupted update."),
                        {QStringLiteral("object-unlocked"), QStringLiteral("unlock")}, true,
                        [this, pm] { return rootStep(tr("Removing lock files"), pm->removeLockScript()); }};
    m_actions << Action{QStringLiteral("keyring"), pkgSection, tr("Reinstall keyrings"),
                        tr("Fixes signature / GPG key errors during updates by reinstalling the distribution keyrings."),
                        {QStringLiteral("dialog-password"), QStringLiteral("security-high")}, false,
                        [this, pm] { return rootStep(tr("Reinstalling keyrings"), pm->keyringScript()); }};
    m_actions << Action{QStringLiteral("cache"), pkgSection, tr("Clear package cache"),
                        tr("Frees disk space by deleting downloaded package files."),
                        {QStringLiteral("edit-clear-all"), QStringLiteral("edit-clear")}, true,
                        [this, pm] { return rootStep(tr("Cleaning package cache"), pm->cleanCacheScript()); }};
    m_actions << Action{QStringLiteral("orphans"), pkgSection, tr("Remove orphan packages"),
                        tr("Removes dependencies that are no longer needed by any installed package."),
                        {QStringLiteral("edit-delete"), QStringLiteral("user-trash")}, true,
                        [this, pm] { return rootStep(tr("Removing orphan packages"), pm->orphansScript()); }};
    m_actions << Action{QStringLiteral("repair"), pkgSection, tr("Check / repair package database"),
                        tr("Finishes interrupted installations and checks the package database for problems."),
                        {QStringLiteral("tools-check-spelling"), QStringLiteral("checkbox")}, false,
                        [this, pm] { return rootStep(tr("Repairing package database"), pm->repairScript()); }};
    m_actions << Action{QStringLiteral("gaming"), pkgSection, tr("Install gaming essentials"),
                        tr("Steam, Lutris, Wine, GameMode, MangoHud and ProtonUp-Qt in one go."),
                        {QStringLiteral("applications-games"), QStringLiteral("input-gaming")}, true,
                        [this] { return gamingSteps(); }};

    m_actions << Action{QStringLiteral("flathub"), flatSection, tr("Enable Flathub"),
                        tr("Installs Flatpak if needed and adds the Flathub repository."),
                        {QStringLiteral("flatpak-discover"), QStringLiteral("package-x-generic")}, false,
                        [this, pm] { return rootStep(tr("Setting up Flathub"), Flatpak::ensureScript(*pm)); }};
    m_actions << Action{QStringLiteral("flatpak-update"), flatSection, tr("Update Flatpak applications"),
                        tr("Updates all system-wide Flatpak applications and runtimes."),
                        {QStringLiteral("system-software-update")}, false, [this] {
                            return Flatpak::available() ? rootStep(tr("Updating Flatpak"), Flatpak::updateScript()) : StepList{};
                        }};
    m_actions << Action{QStringLiteral("flatpak-repair"), flatSection, tr("Repair Flatpak"),
                        tr("Verifies installed Flatpaks and removes runtimes that are no longer used."),
                        {QStringLiteral("tools-wizard")}, false, [this] {
                            return Flatpak::available() ? rootStep(tr("Repairing Flatpak"), Flatpak::repairScript()) : StepList{};
                        }};

    m_actions << Action{QStringLiteral("initramfs"), sysSection, tr("Rebuild initramfs"),
                        tr("Regenerates the initial ramdisk with mkinitcpio, dracut, update-initramfs or booster."),
                        {QStringLiteral("drive-harddisk"), QStringLiteral("media-flash")}, true, [this] {
                            return rootStep(tr("Rebuilding initramfs"),
                                            QStringLiteral(
                                                "if command -v mkinitcpio >/dev/null 2>&1; then mkinitcpio -P\n"
                                                "elif command -v update-initramfs >/dev/null 2>&1; then update-initramfs -u -k all\n"
                                                "elif command -v dracut >/dev/null 2>&1; then dracut --regenerate-all --force\n"
                                                "elif command -v booster >/dev/null 2>&1; then booster build --force /boot/booster-$(uname -r).img\n"
                                                "else ")
                                                + Shell::echo(tr("No initramfs generator found."))
                                                + QStringLiteral("; exit 1; fi"));
                        }};
    m_actions << Action{QStringLiteral("bootloader"), sysSection, tr("Update bootloader configuration"),
                        tr("Regenerates the GRUB menu (or systemd-boot / Limine entries) so new kernels show up."),
                        {QStringLiteral("system-reboot")}, true, [this] {
                            return rootStep(tr("Updating bootloader"),
                                            QStringLiteral(
                                                "if command -v update-grub >/dev/null 2>&1; then update-grub\n"
                                                "elif command -v grub2-mkconfig >/dev/null 2>&1; then grub2-mkconfig -o /boot/grub2/grub.cfg\n"
                                                "elif command -v grub-mkconfig >/dev/null 2>&1 && [ -d /boot/grub ]; then grub-mkconfig -o /boot/grub/grub.cfg\n"
                                                "elif command -v sdboot-manage >/dev/null 2>&1; then sdboot-manage gen\n"
                                                "elif command -v limine-update >/dev/null 2>&1; then limine-update\n"
                                                "elif command -v bootctl >/dev/null 2>&1 && bootctl is-installed >/dev/null 2>&1; then bootctl update || true\n"
                                                "else ")
                                                + Shell::echo(tr("No supported bootloader found."))
                                                + QStringLiteral("; exit 1; fi"));
                        }};
    m_actions << Action{QStringLiteral("firmware"), sysSection, tr("Update firmware"),
                        tr("Checks the Linux Vendor Firmware Service (fwupd) for BIOS and device firmware updates."),
                        {QStringLiteral("cpu"), QStringLiteral("hwinfo")}, false, [this, pm] {
                            QString script;
                            if (!Shell::commandExists(QStringLiteral("fwupdmgr"))) {
                                if (!pm->supportsNative())
                                    return StepList{};
                                script += pm->installScript({QStringLiteral("fwupd")}) + QLatin1Char('\n');
                            }
                            script += QStringLiteral("fwupdmgr refresh --force || true\n"
                                                     "fwupdmgr get-updates || true\n"
                                                     "fwupdmgr update --assume-yes --no-reboot-check || [ $? -eq 2 ]");
                            return rootStep(tr("Updating firmware"), script);
                        }};
}

StepList FixesPage::gamingSteps()
{
    if (!m_ctx.pm->supportsNative() && !Flatpak::available())
        return {};
    QList<const AppEntry *> apps;
    for (const char *id : {"steam", "lutris", "wine", "gamemode", "mangohud", "protonup-qt"})
        if (const AppEntry *a = m_catalog.find(QLatin1String(id)))
            apps << a;
    if (apps.isEmpty())
        return {};
    // Installed state is only needed for removals; an empty state is fine here
    // because every package manager skips already-installed packages.
    return Installer::buildSteps(m_ctx, apps, {}, Installer::InstalledState{}, false);
}

void FixesPage::runAction(const QString &id)
{
    for (const Action &a : m_actions) {
        if (a.id != id)
            continue;
        const StepList steps = a.build();
        if (steps.isEmpty()) {
            QMessageBox::information(this, a.title, tr("This action is not supported on your system."));
            return;
        }
        if (a.confirm
            && QMessageBox::question(this, a.title, a.description + QStringLiteral("\n\n") + tr("Do you want to continue?"))
                   != QMessageBox::Yes)
            return;
        RunDialog::run(this, a.title, steps);
        return;
    }
}
