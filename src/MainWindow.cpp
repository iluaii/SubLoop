#include "MainWindow.h"
#include <QFileDialog>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QMessageBox>
#include <QListWidget>
#include <QMenu>
#include <QWidgetAction>
#include <QResizeEvent>
#include <QFrame>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QFormLayout>
#include <QInputDialog>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QDesktopServices>
#include <QUrl>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QStackedWidget>
#include <QSettings>
#include <QFile>
#include <QLineEdit>
#include <QComboBox>
#include <QIcon>
#include <QGraphicsOpacityEffect>
#include <QApplication>
#include <QStandardPaths>
#include <QDir>
#include <functional>
#include "import/StatementImporter.h"
#include "detect/SubscriptionDetector.h"
#include "AddSubscriptionDialog.h"
#include "SubscriptionCardWidget.h"
#include "i18n.h"
#include "Theme.h"
#include "DebugClock.h"
#include "Autostart.h"
#include <QSystemTrayIcon>
#include <QTimer>
#include <QDateEdit>
#include <QDialog>

namespace {

// A plain filled rectangle rather than QFrame::VLine — VLine is drawn by the
// native style (often as an inset groove) and QSS background-color doesn't
// reliably paint over that, which is why sizing it never visibly changed anything.
// Colored via the "separator" object name in the global theme stylesheet.
QWidget* verticalSeparator(QWidget* parent) {
    auto* line = new QWidget(parent);
    line->setObjectName("separator");
    // setFixedWidth alone leaves the height unconstrained (unlike setFixedSize,
    // which also caps maximumHeight and defeats the Expanding policy below).
    line->setFixedWidth(1);
    line->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    line->setAutoFillBackground(true);
    return line;
}

// A widget that closes the side menu when clicked, used as the dimmed backdrop
// behind it — clicking anywhere outside the menu itself dismisses it.
class ClickCatcher : public QWidget {
public:
    using QWidget::QWidget;
    std::function<void()> onClick;

protected:
    void mousePressEvent(QMouseEvent*) override {
        if (onClick) onClick();
    }
};

// A label that reacts to its own clicks — used for the version label, which
// enters debug mode after five taps rather than exposing it as a visible toggle.
class ClickableLabel : public QLabel {
public:
    using QLabel::QLabel;
    std::function<void()> onClick;

protected:
    void mousePressEvent(QMouseEvent*) override {
        if (onClick) onClick();
    }
};

// A flat, left-aligned text button for the side menu. Color and hover state come
// from the "menuButton" object name in the global theme stylesheet; focus is
// disabled so it doesn't stay highlighted after being clicked.
QPushButton* makeMenuButton(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("menuButton");
    button->setFlat(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("SubLoop");
    setWindowIcon(QIcon(":/icons/app.svg"));

    // A relative path here would depend on the process's working directory,
    // which differs between a manual launch and an autostart launch (and across
    // platforms) — this is the one location Qt guarantees is writable and stable.
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_db.open(dataDir + "/subloop.db");

    // Top bar: hamburger | separator | filters | separator | category tabs
    m_hamburgerButton = new QPushButton(this);
    m_hamburgerButton->setIconSize(QSize(14, 14));
    m_hamburgerButton->setFixedSize(24, 24);
    m_hamburgerButton->setFlat(true);
    m_hamburgerButton->setFocusPolicy(Qt::NoFocus);
    connect(m_hamburgerButton, &QPushButton::clicked, this, &MainWindow::toggleSideMenu);

    auto* filtersButton = new QPushButton(translate("filters"), this);
    filtersButton->setFlat(true);
    filtersButton->setFocusPolicy(Qt::NoFocus);
    connect(filtersButton, &QPushButton::clicked, this, &MainWindow::openFiltersPopup);

    // Hidden unless debug mode is on (see onVersionLabelClicked) — a dev-only
    // panel for testing reminders without waiting on the real calendar.
    m_debugButton = new QPushButton(this);
    m_debugButton->setIcon(QIcon(isLightTheme() ? ":/icons/wrench-light.svg" : ":/icons/wrench.svg"));
    m_debugButton->setIconSize(QSize(14, 14));
    m_debugButton->setFixedSize(24, 24);
    m_debugButton->setFlat(true);
    m_debugButton->setFocusPolicy(Qt::NoFocus);
    m_debugButton->setToolTip(translate("debug_menu"));
    m_debugButton->setVisible(QSettings().value("debugMode", false).toBool());
    connect(m_debugButton, &QPushButton::clicked, this, &MainWindow::openDebugMenu);

    m_tabsLayout = new QHBoxLayout;

    // A dedicated fixed-height widget (not just a bare layout) so its background
    // and the separators inside it have an unambiguous height to fill — previously
    // the row's visible height depended on sibling content and left the separators
    // short of whatever empty space sat below them before the list started.
    auto* topBarWidget = new QWidget(this);
    topBarWidget->setObjectName("topBar");
    topBarWidget->setFixedHeight(30);

    auto* topBar = new QHBoxLayout(topBarWidget);
    topBar->setContentsMargins(12, 3, 12, 3);
    topBar->setSpacing(12);
    topBar->addWidget(m_hamburgerButton);
    topBar->addWidget(verticalSeparator(topBarWidget));
    topBar->addWidget(filtersButton);
    topBar->addWidget(verticalSeparator(topBarWidget));
    topBar->addWidget(m_debugButton);
    topBar->addLayout(m_tabsLayout);
    topBar->addStretch();

    m_subscriptionList = new QListWidget(this);
    m_subscriptionList->setObjectName("subscriptionList");
    m_subscriptionList->setSelectionMode(QAbstractItemView::NoSelection);
    // NoSelection stops items from being selectable, but Qt still tracks a
    // "current item" (usually the first one) and draws a focus rectangle around
    // it — that's the extra line under the first card that faded when the window
    // lost focus. Disabling keyboard focus on the widget removes it entirely.
    m_subscriptionList->setFocusPolicy(Qt::NoFocus);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(topBarWidget);
    layout->addWidget(m_subscriptionList, 1);
    setCentralWidget(central);

    // Floating "+" button in the bottom-right corner opens a small popup menu
    // instead of permanently occupying screen space with two separate buttons.
    m_fab = new QPushButton(this);
    m_fab->setObjectName("fab");
    m_fab->setIcon(QIcon(":/icons/plus.svg"));
    m_fab->setIconSize(QSize(22, 22));
    m_fab->setFixedSize(56, 56);
    m_fab->setFocusPolicy(Qt::NoFocus);
    connect(m_fab, &QPushButton::clicked, this, [this]() {
        auto* menu = new QMenu(this);
        menu->addAction(translate("import_statement"), this, &MainWindow::onImportClicked);
        menu->addAction(translate("add_manually"), this, &MainWindow::onAddSubscriptionClicked);

        const QPoint above(m_fab->x(), m_fab->y() - menu->sizeHint().height() - 8);
        menu->popup(mapToGlobal(above));
    });

    // Dimmed backdrop shown behind the side menu while it's open — clicking it,
    // or pressing Escape, closes the menu.
    m_menuOverlay = new ClickCatcher(this);
    m_menuOverlay->setStyleSheet("background-color: rgba(0, 0, 0, 120);");
    static_cast<ClickCatcher*>(m_menuOverlay)->onClick = [this]() {
        if (m_sideMenuOpen) toggleSideMenu();
    };
    m_menuOverlay->hide();

    // Side menu: slides in from the left, full height, 30% of the window's width.
    // Its content is a stack — "Настройки" swaps the visible page in place,
    // "О приложении" opens a separate popup instead.
    m_sideMenu = new QWidget(this);
    m_sideMenu->setObjectName("sideMenu");
    m_sideMenu->setAutoFillBackground(true);

    m_sideMenuStack = new QStackedWidget(m_sideMenu);
    m_sideMenuStack->addWidget(buildMainMenuPage());
    m_sideMenuStack->addWidget(buildSettingsPage());

    auto* sideMenuLayout = new QVBoxLayout(m_sideMenu);
    sideMenuLayout->setContentsMargins(0, 0, 0, 0);
    sideMenuLayout->addWidget(m_sideMenuStack);

    // System tray: lets reminders fire even if the window is closed/minimized,
    // which is the whole reason autostart exists — the app can run quietly in
    // the background and still notify about upcoming charges.
    m_trayIcon = new QSystemTrayIcon(QIcon(":/icons/app.svg"), this);
    m_trayIcon->setToolTip("SubLoop");

    auto* trayMenu = new QMenu(this);
    trayMenu->addAction(translate("open_window"), this, [this]() {
        showNormal();
        raise();
        activateWindow();
    });
    trayMenu->addSeparator();
    trayMenu->addAction(translate("quit"), qApp, &QApplication::quit);
    m_trayIcon->setContextMenu(trayMenu);

    connect(m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason != QSystemTrayIcon::DoubleClick && reason != QSystemTrayIcon::Trigger) return;
        showNormal();
        raise();
        activateWindow();
    });
    m_trayIcon->show();

    m_reminderManager = new ReminderManager(m_db, *m_trayIcon, this);

    // Check once shortly after startup (importing/creating subscriptions before
    // this point shouldn't itself trigger a notification burst) and then hourly.
    m_reminderTimer = new QTimer(this);
    m_reminderTimer->setInterval(60 * 60 * 1000);
    connect(m_reminderTimer, &QTimer::timeout, m_reminderManager, &ReminderManager::checkNow);
    m_reminderTimer->start();
    QTimer::singleShot(2000, m_reminderManager, &ReminderManager::checkNow);

    applyTheme();
    refreshCategoryTabs();
    refreshSubscriptionList();
    repositionSideMenu(false);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    repositionFab();
    repositionSideMenu(false);
}

void MainWindow::repositionFab() {
    if (!m_fab) return;
    const int margin = 24;
    m_fab->move(width() - m_fab->width() - margin, height() - m_fab->height() - margin);
    m_fab->raise();
}

void MainWindow::repositionSideMenu(bool animate) {
    if (!m_sideMenu) return;

    const int menuWidth = static_cast<int>(width() * 0.3);
    const QRect openGeometry(0, 0, menuWidth, height());
    const QRect closedGeometry(-menuWidth, 0, menuWidth, height());
    const QRect targetGeometry = m_sideMenuOpen ? openGeometry : closedGeometry;

    m_menuOverlay->setGeometry(0, 0, width(), height());

    if (!animate) {
        m_sideMenu->setGeometry(targetGeometry);
        m_menuOverlay->setVisible(m_sideMenuOpen);
        m_menuOverlay->raise();
        m_sideMenu->raise();
        return;
    }

    // Show the backdrop immediately when opening; keep it visible through the
    // closing animation and only hide it once the menu has fully slid away.
    if (m_sideMenuOpen) m_menuOverlay->show();

    auto* menuAnimation = new QPropertyAnimation(m_sideMenu, "geometry", this);
    menuAnimation->setDuration(200);
    menuAnimation->setStartValue(m_sideMenu->geometry());
    menuAnimation->setEndValue(targetGeometry);

    if (!m_sideMenuOpen) {
        connect(menuAnimation, &QPropertyAnimation::finished, m_menuOverlay, &QWidget::hide);
    }

    m_menuOverlay->raise();
    m_sideMenu->raise();
    menuAnimation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::toggleSideMenu() {
    m_sideMenuOpen = !m_sideMenuOpen;
    repositionSideMenu(true);

    // Always come back to the main page next time the menu opens, rather than
    // staying stuck on whatever page it was showing when it got closed. No
    // animation here — the menu itself is sliding out of view at the same time.
    if (!m_sideMenuOpen) m_sideMenuStack->setCurrentIndex(0);
}

void MainWindow::switchSideMenuPage(int index) {
    if (index == m_sideMenuStack->currentIndex()) return;

    // A quick crossfade rather than an instant swap, so switching between the
    // main menu and settings doesn't feel like a jump cut.
    auto* effect = new QGraphicsOpacityEffect(m_sideMenuStack);
    m_sideMenuStack->setGraphicsEffect(effect);

    auto* fadeOut = new QPropertyAnimation(effect, "opacity", this);
    fadeOut->setDuration(120);
    fadeOut->setStartValue(1.0);
    fadeOut->setEndValue(0.0);

    connect(fadeOut, &QPropertyAnimation::finished, this, [this, index, effect]() {
        m_sideMenuStack->setCurrentIndex(index);

        auto* fadeIn = new QPropertyAnimation(effect, "opacity", this);
        fadeIn->setDuration(120);
        fadeIn->setStartValue(0.0);
        fadeIn->setEndValue(1.0);
        connect(fadeIn, &QPropertyAnimation::finished, this, [this]() {
            m_sideMenuStack->setGraphicsEffect(nullptr);
        });
        fadeIn->start(QAbstractAnimation::DeleteWhenStopped);
    });

    fadeOut->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::applyTheme() {
    // One app-wide stylesheet drives almost everything (see Theme.h); Qt re-polishes
    // every widget automatically when it changes, so this alone updates dialogs,
    // combo boxes, buttons etc. without touching them individually.
    qApp->setStyleSheet(buildAppStyleSheet(currentTheme()));

    // SVG icons are baked to a fixed stroke color and don't follow the stylesheet,
    // so a plain white icon would vanish on a light background — swap the asset.
    m_hamburgerButton->setIcon(QIcon(isLightTheme() ? ":/icons/menu-light.svg" : ":/icons/menu.svg"));
    m_debugButton->setIcon(QIcon(isLightTheme() ? ":/icons/wrench-light.svg" : ":/icons/wrench.svg"));

    // Anything that bakes theme colors into a per-instance stylesheet or an icon at
    // construction time (tab buttons, cards, the settings/menu pages themselves)
    // needs to be rebuilt rather than just repainted.
    refreshCategoryTabs();
    refreshSubscriptionList();

    // Preserve whichever page was open (theme is switched from the settings page
    // itself, so jumping back to the main menu right after would be jarring).
    const int previousIndex = m_sideMenuStack->currentIndex();

    QWidget* oldMainPage = m_sideMenuStack->widget(0);
    QWidget* oldSettingsPage = m_sideMenuStack->widget(1);
    m_sideMenuStack->addWidget(buildMainMenuPage());
    m_sideMenuStack->addWidget(buildSettingsPage());
    m_sideMenuStack->removeWidget(oldMainPage);
    m_sideMenuStack->removeWidget(oldSettingsPage);
    delete oldMainPage;
    delete oldSettingsPage;
    m_sideMenuStack->setCurrentIndex(previousIndex);
}

void MainWindow::onVersionLabelClicked() {
    ++m_versionClickCount;
    if (m_versionClickCount < 5) return;

    m_versionClickCount = 0;
    setDebugMode(!QSettings().value("debugMode", false).toBool());
}

void MainWindow::setDebugMode(bool enabled) {
    QSettings().setValue("debugMode", enabled);
    m_debugButton->setVisible(enabled);
    // Rebuilds the version label with the new text ("Debug" vs the version number).
    applyTheme();
}

void MainWindow::openDebugMenu() {
    QMenu menu(this);
    menu.addAction(translate("debug_change_date"), this, &MainWindow::onDebugChangeDateClicked);

    auto* resetDateAction = menu.addAction(translate("debug_reset_date"), this, [this]() {
        clearDebugDateOverride();
        refreshSubscriptionList();
    });
    resetDateAction->setEnabled(hasDebugDateOverride());

    menu.addSeparator();
    menu.addAction(translate("debug_test_reminder"), this, [this]() {
        m_reminderManager->sendTestNotification();
    });
    menu.addAction(translate("debug_check_reminders_now"), this, [this]() {
        m_reminderManager->checkNow();
    });

    menu.exec(m_debugButton->mapToGlobal(QPoint(0, m_debugButton->height())));
}

void MainWindow::onDebugChangeDateClicked() {
    QDialog dialog(this);
    dialog.setWindowTitle(translate("debug_date_title"));

    auto* label = new QLabel(translate("debug_date_label"), &dialog);
    label->setWordWrap(true);

    auto* dateEdit = new QDateEdit(effectiveToday(), &dialog);
    dateEdit->setCalendarPopup(true);
    dateEdit->setDisplayFormat(QSettings().value("dateFormat", "dd.MM.yyyy").toString());

    auto* okButton = new QPushButton(translate("continue"), &dialog);
    okButton->setObjectName("primaryButton");
    connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    auto* layout = new QVBoxLayout(&dialog);
    layout->addWidget(label);
    layout->addWidget(dateEdit);
    layout->addWidget(okButton);

    if (dialog.exec() != QDialog::Accepted) return;

    setDebugDateOverride(dateEdit->date());
    refreshSubscriptionList();
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape && m_sideMenuOpen) {
        toggleSideMenu();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

QWidget* MainWindow::buildMainMenuPage() {
    auto* page = new QWidget;

    auto* githubButton = makeMenuButton("GitHub", page);
    connect(githubButton, &QPushButton::clicked, this, []() {
        // TODO: point this at the real repository once it exists.
        QDesktopServices::openUrl(QUrl("https://github.com/"));
    });

    auto* settingsButton = makeMenuButton(translate("settings"), page);
    connect(settingsButton, &QPushButton::clicked, this, [this]() {
        switchSideMenuPage(1);
    });

    auto* aboutButton = makeMenuButton(translate("about"), page);
    connect(aboutButton, &QPushButton::clicked, this, &MainWindow::showAboutPopup);

    const bool debugMode = QSettings().value("debugMode", false).toBool();
    auto* versionLabel = new ClickableLabel(debugMode ? "Debug" : "0.1.0 Release", page);
    versionLabel->setAlignment(Qt::AlignCenter);
    versionLabel->setStyleSheet(QString("color: %1; padding: 12px;").arg(currentTheme().textMuted));
    versionLabel->onClick = [this]() { onVersionLabelClicked(); };

    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(githubButton);
    layout->addStretch();
    layout->addWidget(settingsButton);
    layout->addWidget(aboutButton);
    layout->addWidget(versionLabel);

    return page;
}

QWidget* MainWindow::buildSettingsPage() {
    auto* page = new QWidget;

    auto* backButton = makeMenuButton(translate("back"), page);
    backButton->setIcon(QIcon(isLightTheme() ? ":/icons/back-light.svg" : ":/icons/back.svg"));
    backButton->setIconSize(QSize(16, 16));
    connect(backButton, &QPushButton::clicked, this, [this]() {
        switchSideMenuPage(0);
    });

    auto label = [this](const QString& text) {
        auto* l = new QLabel(text);
        l->setStyleSheet(QString("color: %1; padding: 12px 12px 0 12px;").arg(currentTheme().textMuted));
        return l;
    };

    // Language: Russian is the current default; live-switches all UI text by
    // rebuilding the same widgets applyTheme() already rebuilds for theme changes.
    auto* languageEdit = new QComboBox(page);
    languageEdit->addItem("Русский", "ru");
    languageEdit->addItem("English", "en");
    {
        const int index = languageEdit->findData(currentLanguage());
        languageEdit->setCurrentIndex(index >= 0 ? index : 0);
    }
    connect(languageEdit, &QComboBox::currentIndexChanged, this, [languageEdit](int index) {
        QSettings().setValue("language", languageEdit->itemData(index).toString());
    });
    connect(languageEdit, &QComboBox::currentIndexChanged, this, &MainWindow::applyTheme, Qt::QueuedConnection);

    // Theme: dark is the current default; live-switches everything via applyTheme().
    auto* themeEdit = new QComboBox(page);
    themeEdit->addItem(translate("theme_dark"), "dark");
    themeEdit->addItem(translate("theme_light"), "light");
    {
        const int index = themeEdit->findData(currentThemeName());
        themeEdit->setCurrentIndex(index >= 0 ? index : 0);
    }
    connect(themeEdit, &QComboBox::currentIndexChanged, this, [themeEdit](int index) {
        QSettings().setValue("theme", themeEdit->itemData(index).toString());
    });
    // Applying the theme rebuilds this very page (see applyTheme()), so it must
    // happen after currentIndexChanged has fully returned, not from inside it.
    connect(themeEdit, &QComboBox::currentIndexChanged, this, &MainWindow::applyTheme, Qt::QueuedConnection);

    // Applied wherever a date is shown to the user: the subscription card's
    // "next charge" date and the purchase-date picker in the add/edit dialog.
    auto* dateFormatEdit = new QComboBox(page);
    dateFormatEdit->addItem("31.12.2026", "dd.MM.yyyy");
    dateFormatEdit->addItem("12/31/2026", "MM/dd/yyyy");
    dateFormatEdit->addItem("2026-12-31", "yyyy-MM-dd");
    dateFormatEdit->addItem("31 Dec 2026", "d MMM yyyy");
    {
        const QString currentFormat = QSettings().value("dateFormat", "dd.MM.yyyy").toString();
        const int index = dateFormatEdit->findData(currentFormat);
        dateFormatEdit->setCurrentIndex(index >= 0 ? index : 0);
    }
    connect(dateFormatEdit, &QComboBox::currentIndexChanged, this, [this, dateFormatEdit](int index) {
        QSettings().setValue("dateFormat", dateFormatEdit->itemData(index).toString());
        // Rebuild the list now so the new format is visible immediately, rather
        // than leaving already-built cards showing the old one until next refresh.
        refreshSubscriptionList();
    });

    // Default currency is real: it's read by AddSubscriptionDialog whenever a
    // brand new subscription is being created (not editing/importing an existing one).
    auto* currencyEdit = new QComboBox(page);
    currencyEdit->addItems({"RUB", "USD", "UAH"});
    currencyEdit->setCurrentText(defaultCurrency());
    connect(currencyEdit, &QComboBox::currentTextChanged, this, [](const QString& value) {
        QSettings().setValue("defaultCurrency", value);
    });

    // Toggle button whose label reflects current state; needed so reminder checks
    // can run even when the app isn't manually opened (see ReminderManager).
    auto* autostartButton = makeMenuButton(
        isAutostartEnabled() ? translate("autostart_on") : translate("autostart_off"), page
    );
    connect(autostartButton, &QPushButton::clicked, this, [this]() {
        setAutostartEnabled(!isAutostartEnabled());
        applyTheme();
    });

    auto* exportButton = makeMenuButton(translate("export_data"), page);
    connect(exportButton, &QPushButton::clicked, this, &MainWindow::onExportDataClicked);

    auto* importButton = makeMenuButton(translate("import_data"), page);
    connect(importButton, &QPushButton::clicked, this, &MainWindow::onImportDataClicked);

    auto* clearButton = makeMenuButton(translate("delete_all_data"), page);
    clearButton->setObjectName("dangerButton");
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::onClearDataClicked);

    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(backButton);
    layout->addWidget(label(translate("language")));
    layout->addWidget(languageEdit);
    layout->addWidget(label(translate("personalization")));
    layout->addWidget(themeEdit);
    layout->addWidget(label(translate("default_currency")));
    layout->addWidget(currencyEdit);
    layout->addWidget(label(translate("date_format")));
    layout->addWidget(dateFormatEdit);
    layout->addWidget(label(translate("autostart")));
    layout->addWidget(autostartButton);
    layout->addWidget(label(translate("data_section")));
    layout->addWidget(exportButton);
    layout->addWidget(importButton);
    layout->addWidget(clearButton);
    layout->addStretch();

    return page;
}

QString MainWindow::defaultCurrency() const {
    return QSettings().value("defaultCurrency", "RUB").toString();
}

void MainWindow::onExportDataClicked() {
    const QString dest = QFileDialog::getSaveFileName(this, translate("export_data"), "subloop_backup.db", translate("sqlite_files"));
    if (dest.isEmpty()) return;

    if (QFile::exists(dest)) QFile::remove(dest);

    if (QFile::copy(m_db.path(), dest)) {
        QMessageBox::information(this, translate("export_data"), translate("export_success"));
    } else {
        QMessageBox::warning(this, translate("export_data"), translate("export_failed"));
    }
}

void MainWindow::onImportDataClicked() {
    const QString src = QFileDialog::getOpenFileName(this, translate("import_data"), QString(), translate("sqlite_files"));
    if (src.isEmpty()) return;

    const auto answer = QMessageBox::warning(
        this,
        translate("import_data"),
        translate("import_confirm_body"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    if (answer != QMessageBox::Yes) return;

    const QString dbPath = m_db.path();
    m_db.close();
    QFile::remove(dbPath);
    QFile::copy(src, dbPath);
    m_db.open(dbPath);

    m_selectedCategoryIds.clear();
    refreshCategoryTabs();
    refreshSubscriptionList();
}

void MainWindow::onClearDataClicked() {
    const auto answer = QMessageBox::warning(
        this,
        translate("clear_data_title"),
        translate("clear_data_body"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    if (answer != QMessageBox::Yes) return;

    m_db.clearAllData();
    m_selectedCategoryIds.clear();
    refreshCategoryTabs();
    refreshSubscriptionList();
}

void MainWindow::showAboutPopup() {
    QMessageBox::about(
        this,
        translate("about"),
        currentLanguage() == "en"
            ? "SubLoop 0.1.0\n\nLocal subscription tracker."
            : "SubLoop 0.1.0\n\nЛокальный трекер подписок."
    );
}

void MainWindow::refreshCategoryTabs() {
    QLayoutItem* item;
    while ((item = m_tabsLayout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }

    const auto& theme = currentTheme();
    auto makeTabButton = [this, &theme](const QString& text, bool active) {
        auto* button = new QPushButton(text, this);
        button->setFlat(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet(
            QString(
                "QPushButton { border: 1px solid %1; border-radius: 8px; padding: 4px 12px; color: %2; }"
                "QPushButton:hover, QPushButton:pressed { color: %3; }"
            )
                .arg(active ? theme.accent : theme.border)
                .arg(active ? theme.accent : theme.textSecondary)
                .arg(theme.textPrimary)
        );
        return button;
    };

    auto* allTab = makeTabButton(translate("all"), m_selectedCategoryIds.isEmpty());
    connect(allTab, &QPushButton::clicked, this, [this]() {
        m_selectedCategoryIds.clear();
        refreshCategoryTabs();
        refreshSubscriptionList();
    });
    m_tabsLayout->addWidget(allTab);

    for (const auto& category : m_db.allCategories()) {
        auto* tab = makeTabButton(category.name, m_selectedCategoryIds.contains(category.id));
        connect(tab, &QPushButton::clicked, this, [this, categoryId = category.id]() {
            m_selectedCategoryIds = {categoryId};
            refreshCategoryTabs();
            refreshSubscriptionList();
        });

        tab->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(tab, &QPushButton::customContextMenuRequested, this,
            [this, tab, categoryId = category.id, categoryName = category.name](const QPoint& pos) {
                QMenu contextMenu(this);
                QAction* renameAction = contextMenu.addAction(translate("rename"));
                QAction* deleteAction = contextMenu.addAction(translate("delete"));
                QAction* chosen = contextMenu.exec(tab->mapToGlobal(pos));

                if (chosen == renameAction) {
                    const QString newName = QInputDialog::getText(
                        this, translate("rename_category_title"), translate("rename_category_label"), QLineEdit::Normal, categoryName
                    );
                    if (newName.trimmed().isEmpty()) return;

                    m_db.renameCategory(categoryId, newName.trimmed());
                    refreshCategoryTabs();
                    refreshSubscriptionList();
                } else if (chosen == deleteAction) {
                    const auto answer = QMessageBox::question(
                        this, translate("delete_category_title"),
                        translate("delete_category_body").arg(categoryName)
                    );
                    if (answer != QMessageBox::Yes) return;

                    m_selectedCategoryIds.remove(categoryId);
                    m_db.deleteCategory(categoryId);
                    refreshCategoryTabs();
                    refreshSubscriptionList();
                }
            }
        );

        m_tabsLayout->addWidget(tab);
    }

    // A small accent-filled circle with a plus icon, same treatment as the FAB and
    // the dialog's "add category" button — plain text here was easy to overlook
    // next to the bordered pill-shaped tabs.
    auto* addTab = new QPushButton(this);
    addTab->setIcon(QIcon(":/icons/plus.svg"));
    addTab->setIconSize(QSize(10, 10));
    addTab->setFixedSize(22, 22);
    addTab->setFlat(true);
    addTab->setFocusPolicy(Qt::NoFocus);
    addTab->setCursor(Qt::PointingHandCursor);
    addTab->setToolTip(translate("add_tab"));
    addTab->setStyleSheet(
        QString(
            "QPushButton { background-color: %1; border: none; border-radius: 11px; }"
            "QPushButton:hover { background-color: %2; }"
        )
            .arg(theme.accent)
            .arg(theme.accentHover)
    );
    connect(addTab, &QPushButton::clicked, this, &MainWindow::onAddCategoryTabClicked);
    m_tabsLayout->addWidget(addTab);
}

void MainWindow::onAddCategoryTabClicked() {
    const QString name = QInputDialog::getText(this, translate("new_category_title"), translate("new_category_name"));
    if (name.trimmed().isEmpty()) return;

    m_db.getOrCreateCategory(name.trimmed());
    refreshCategoryTabs();
}

void MainWindow::openFiltersPopup() {
    auto* menu = new QMenu(this);
    auto* container = new QWidget(menu);

    auto* categoryList = new QListWidget(container);
    categoryList->setMaximumHeight(120);
    for (const auto& category : m_db.allCategories()) {
        auto* item = new QListWidgetItem(category.name, categoryList);
        item->setData(Qt::UserRole, category.id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(m_selectedCategoryIds.contains(category.id) ? Qt::Checked : Qt::Unchecked);
    }

    auto* minDaysEdit = new QSpinBox(container);
    minDaysEdit->setRange(-3650, 3650);
    minDaysEdit->setSpecialValueText(translate("unlimited"));
    minDaysEdit->setValue(m_minDays);

    auto* maxDaysEdit = new QSpinBox(container);
    maxDaysEdit->setRange(-3650, 3650);
    maxDaysEdit->setSpecialValueText(translate("unlimited"));
    maxDaysEdit->setValue(m_maxDays);

    auto* minPriceEdit = new QDoubleSpinBox(container);
    minPriceEdit->setRange(0.0, 1'000'000.0);
    minPriceEdit->setValue(m_minPrice);

    auto* maxPriceEdit = new QDoubleSpinBox(container);
    maxPriceEdit->setRange(0.0, 1'000'000.0);
    maxPriceEdit->setValue(m_maxPrice);

    auto* form = new QFormLayout;
    form->addRow(translate("categories"), categoryList);
    form->addRow(translate("days_left_from"), minDaysEdit);
    form->addRow(translate("days_left_to"), maxDaysEdit);
    form->addRow(translate("price_from"), minPriceEdit);
    form->addRow(translate("price_to"), maxPriceEdit);

    auto* applyButton = new QPushButton(translate("apply"), container);
    applyButton->setObjectName("primaryButton");
    applyButton->setFocusPolicy(Qt::NoFocus);
    auto* resetButton = new QPushButton(translate("reset"), container);
    resetButton->setFocusPolicy(Qt::NoFocus);

    auto* buttonsRow = new QHBoxLayout;
    buttonsRow->addWidget(applyButton);
    buttonsRow->addWidget(resetButton);

    auto* layout = new QVBoxLayout(container);
    layout->addLayout(form);
    layout->addLayout(buttonsRow);

    connect(applyButton, &QPushButton::clicked, this, [this, categoryList, minDaysEdit, maxDaysEdit, minPriceEdit, maxPriceEdit, menu]() {
        QSet<int> selected;
        for (int i = 0; i < categoryList->count(); ++i) {
            const auto* item = categoryList->item(i);
            if (item->checkState() == Qt::Checked) {
                selected.insert(item->data(Qt::UserRole).toInt());
            }
        }
        m_selectedCategoryIds = selected;
        m_minDays = minDaysEdit->value();
        m_maxDays = maxDaysEdit->value();
        m_minPrice = minPriceEdit->value();
        m_maxPrice = maxPriceEdit->value();

        refreshCategoryTabs();
        refreshSubscriptionList();
        menu->close();
    });

    connect(resetButton, &QPushButton::clicked, this, [this, menu]() {
        m_selectedCategoryIds.clear();
        m_minDays = -3650;
        m_maxDays = 3650;
        m_minPrice = 0.0;
        m_maxPrice = 1'000'000.0;

        refreshCategoryTabs();
        refreshSubscriptionList();
        menu->close();
    });

    auto* widgetAction = new QWidgetAction(menu);
    widgetAction->setDefaultWidget(container);
    menu->addAction(widgetAction);
    menu->exec(mapToGlobal(QPoint(0, 0)));
}

bool MainWindow::passesFilters(const Subscription& subscription, const QVector<int>& categoryIds) const {
    if (!m_selectedCategoryIds.isEmpty()) {
        bool matchesAny = false;
        for (int id : categoryIds) {
            if (m_selectedCategoryIds.contains(id)) {
                matchesAny = true;
                break;
            }
        }
        if (!matchesAny) return false;
    }

    const int daysRemaining = subscription.daysRemaining();
    if (daysRemaining < m_minDays || daysRemaining > m_maxDays) return false;
    if (subscription.amount < m_minPrice || subscription.amount > m_maxPrice) return false;

    return true;
}

void MainWindow::refreshSubscriptionList() {
    m_subscriptionList->clear();

    for (const auto& subscription : m_db.allSubscriptions()) {
        const auto categories = m_db.categoriesForSubscription(subscription.id);
        QVector<int> categoryIds;
        QStringList categoryNames;
        for (const auto& category : categories) {
            categoryIds.push_back(category.id);
            categoryNames.push_back(category.name);
        }

        if (!passesFilters(subscription, categoryIds)) continue;

        auto* card = new SubscriptionCardWidget(subscription, categoryNames);
        connect(card, &SubscriptionCardWidget::deleteRequested, this, [this](int id) {
            m_db.deleteSubscription(id);
            refreshSubscriptionList();
        });
        connect(card, &SubscriptionCardWidget::editRequested, this, &MainWindow::onEditSubscriptionRequested);

        auto* item = new QListWidgetItem(m_subscriptionList);
        item->setSizeHint(card->sizeHint());
        m_subscriptionList->addItem(item);
        m_subscriptionList->setItemWidget(item, card);
    }

    repositionFab();
}

void MainWindow::onEditSubscriptionRequested(Subscription subscription) {
    const auto existingCategories = m_db.categoriesForSubscription(subscription.id);
    QVector<int> existingCategoryIds;
    for (const auto& category : existingCategories) existingCategoryIds.push_back(category.id);

    AddSubscriptionDialog dialog(m_db, this, subscription, existingCategoryIds);
    if (dialog.exec() != QDialog::Accepted) return;

    m_db.updateSubscriptionById(subscription.id, dialog.result());
    m_db.setSubscriptionCategories(subscription.id, dialog.selectedCategoryIds());
    refreshCategoryTabs();
    refreshSubscriptionList();
}

void MainWindow::onImportClicked() {
    const QString path = QFileDialog::getOpenFileName(this, translate("import_statement_title"), QString(), translate("csv_files"));
    if (path.isEmpty()) return;

    StatementImporter importer(m_db);
    importer.setDuplicateResolver([this](const Transaction& t) {
        const auto answer = QMessageBox::question(
            this,
            translate("duplicate_transaction_title"),
            translate("duplicate_transaction_body")
                .arg(t.description)
                .arg(t.amount)
                .arg(t.date.toString(Qt::ISODate))
        );
        return answer == QMessageBox::Yes;
    });
    importer.importFile(path);

    // Re-detect subscriptions from the full transaction history now that new data has arrived.
    const auto transactions = m_db.allTransactions();
    SubscriptionDetector detector;
    const auto detectedSubscriptions = detector.detect(transactions);

    if (detectedSubscriptions.size() > 1) {
        // A single statement can easily produce a dozen candidates — reviewing
        // each one in its own dialog doesn't scale (and made it easy to lose
        // track of which window you'd already dismissed). Add everything that
        // isn't already tracked directly, using the detected values as-is;
        // anything wrong can still be fixed afterwards by editing the card.
        int addedCount = 0;
        for (const auto& detected : detectedSubscriptions) {
            Subscription existing;
            if (m_db.findSubscription(detected.merchantName, detected.amount, QString(), existing)) continue;

            Subscription toInsert = detected;
            // Trust the currency the statement itself reported; only fall back to
            // the user's default when the CSV didn't have a currency column at all.
            if (toInsert.currency.isEmpty()) toInsert.currency = defaultCurrency();
            const int id = m_db.insertSubscription(toInsert);
            if (id < 0) continue;

            m_db.setSubscriptionCategories(id, {});
            ++addedCount;
        }

        QMessageBox::information(this, translate("import_statement_title"), translate("bulk_import_summary").arg(addedCount));
    } else {
        for (auto detected : detectedSubscriptions) {
            Subscription existing;
            const bool duplicate = m_db.findSubscription(detected.merchantName, detected.amount, QString(), existing);

            if (duplicate) {
                const auto answer = QMessageBox::question(
                    this,
                    translate("subscription_tracked_title"),
                    translate("subscription_tracked_body")
                        .arg(detected.merchantName)
                        .arg(detected.amount)
                );
                if (answer != QMessageBox::Yes) continue;
            }

            if (detected.currency.isEmpty()) detected.currency = defaultCurrency();

            // With just one candidate, it's still worth letting the user review
            // it — rename it, or set an owner label to tell it apart from an
            // existing one — before it's saved.
            AddSubscriptionDialog dialog(m_db, this, detected);
            if (dialog.exec() != QDialog::Accepted) continue;

            const int id = m_db.insertSubscription(dialog.result());
            m_db.setSubscriptionCategories(id, dialog.selectedCategoryIds());
        }
    }

    refreshCategoryTabs();
    refreshSubscriptionList();
}

void MainWindow::onAddSubscriptionClicked() {
    Subscription prefill;
    prefill.currency = defaultCurrency();

    AddSubscriptionDialog dialog(m_db, this, prefill);
    if (dialog.exec() != QDialog::Accepted) return;

    const auto result = dialog.result();

    Subscription existing;
    const bool duplicate = m_db.findSubscription(result.merchantName, result.amount, result.ownerLabel, existing);
    if (duplicate) {
        const auto answer = QMessageBox::question(
            this,
            translate("subscription_tracked_title"),
            translate("subscription_tracked_body")
                .arg(result.merchantName)
                .arg(result.amount)
        );
        if (answer != QMessageBox::Yes) return;
    }

    const int id = m_db.insertSubscription(result);
    m_db.setSubscriptionCategories(id, dialog.selectedCategoryIds());
    refreshCategoryTabs();
    refreshSubscriptionList();
}
