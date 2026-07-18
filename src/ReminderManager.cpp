#include "ReminderManager.h"
#include "db/Database.h"
#include "i18n.h"
#include <QSystemTrayIcon>

namespace {
// Fires once each, in this order, as a subscription's renewal approaches.
const int kMilestones[] = {10, 5, 1};

QString currencySymbol(const QString& currency) {
    if (currency == "USD") return "$";
    if (currency == "UAH") return "₴";
    return "₽";
}
}

ReminderManager::ReminderManager(Database& db, QSystemTrayIcon& trayIcon, QObject* parent)
    : QObject(parent), m_db(db), m_trayIcon(trayIcon) {}

void ReminderManager::checkNow() {
    if (!m_trayIcon.supportsMessages()) return;

    for (const auto& subscription : m_db.allSubscriptions()) {
        const int daysLeft = subscription.daysRemaining();

        for (int milestone : kMilestones) {
            if (daysLeft != milestone) continue;
            if (m_db.wasReminderSent(subscription.id, milestone)) continue;

            // The singular phrasing ("renews tomorrow") has no day-count placeholder,
            // so it only takes three arguments — chaining a fourth .arg(milestone)
            // onto it triggers "Argument missing" since there's no %4 left to fill.
            QString body = (milestone == 1 ? translate("reminder_body_singular") : translate("reminder_body_plural"))
                .arg(subscription.merchantName)
                .arg(subscription.amount, 0, 'f', 0)
                .arg(currencySymbol(subscription.currency));
            if (milestone != 1) body = body.arg(milestone);

            m_trayIcon.showMessage(translate("reminder_title"), body, QSystemTrayIcon::Information, 10000);
            m_db.markReminderSent(subscription.id, milestone);
        }
    }
}

void ReminderManager::sendTestNotification() {
    m_trayIcon.showMessage(translate("test_reminder_title"), translate("test_reminder_body"), QSystemTrayIcon::Information, 6000);
}
