#pragma once
#include <QObject>

class Database;
class QSystemTrayIcon;

// Checks every subscription against a fixed set of "days until renewal" milestones
// and fires a tray notification the first time a subscription crosses one. Each
// (subscription, milestone) pair is logged in the database so it never fires twice.
class ReminderManager : public QObject {
    Q_OBJECT
public:
    ReminderManager(Database& db, QSystemTrayIcon& trayIcon, QObject* parent = nullptr);

    void checkNow();
    void sendTestNotification();

private:
    Database& m_db;
    QSystemTrayIcon& m_trayIcon;
};
