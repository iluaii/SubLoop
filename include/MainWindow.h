#pragma once
#include <QMainWindow>
#include <QSet>
#include "db/Database.h"
#include "model/Subscription.h"
#include "ReminderManager.h"

class QListWidget;
class QPushButton;
class QHBoxLayout;
class QStackedWidget;
class QSystemTrayIcon;
class QTimer;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onImportClicked();
    void onAddSubscriptionClicked();
    void onEditSubscriptionRequested(Subscription subscription);

private:
    void refreshSubscriptionList();
    void refreshCategoryTabs();
    void repositionFab();
    void repositionSideMenu(bool animate);
    void toggleSideMenu();
    void switchSideMenuPage(int index);
    void openFiltersPopup();
    void onAddCategoryTabClicked();
    void showAboutPopup();
    QWidget* buildMainMenuPage();
    QWidget* buildSettingsPage();
    bool passesFilters(const Subscription& subscription, const QVector<int>& categoryIds) const;
    QString defaultCurrency() const;
    void onExportDataClicked();
    void onImportDataClicked();
    void onClearDataClicked();
    void applyTheme();
    void onVersionLabelClicked();
    void setDebugMode(bool enabled);
    void openDebugMenu();
    void onDebugChangeDateClicked();

    Database m_db;
    QListWidget* m_subscriptionList = nullptr;
    QPushButton* m_fab = nullptr;
    QPushButton* m_hamburgerButton = nullptr;
    QPushButton* m_debugButton = nullptr;
    QHBoxLayout* m_tabsLayout = nullptr;
    int m_versionClickCount = 0;

    QSystemTrayIcon* m_trayIcon = nullptr;
    ReminderManager* m_reminderManager = nullptr;
    QTimer* m_reminderTimer = nullptr;

    QWidget* m_sideMenu = nullptr;
    QStackedWidget* m_sideMenuStack = nullptr;
    QWidget* m_menuOverlay = nullptr;
    bool m_sideMenuOpen = false;

    // Category filter: empty means "Все" (no category restriction).
    QSet<int> m_selectedCategoryIds;

    // Range filters from the filter popup. Sentinel values mean "no limit".
    int m_minDays = -3650;
    int m_maxDays = 3650;
    double m_minPrice = 0.0;
    double m_maxPrice = 1'000'000.0;
};
