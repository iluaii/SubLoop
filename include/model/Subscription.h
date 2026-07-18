#pragma once
#include <QString>
#include <QDate>
#include "DebugClock.h"

struct Subscription {
    int id = -1;
    QString merchantName;
    double amount = 0.0;
    QString currency = "RUB";   // "RUB", "USD" or "UAH" for now

    // Optional label (username/email) to tell apart subscriptions that share
    // a merchant name and amount but belong to different people, e.g. shared accounts.
    QString ownerLabel;
    QString period;        // "monthly", "yearly", etc. — only meaningful for auto-detected subscriptions
    QDate lastSeen;
    bool confirmedByUser = false;

    // Set when the subscription was entered manually rather than detected from imported transactions.
    QDate purchaseDate;
    int durationDays = 0;

    // Days remaining until purchaseDate + durationDays, relative to today (or the
    // debug-overridden date, if one is set). Negative if already expired.
    int daysRemaining() const {
        if (!purchaseDate.isValid() || durationDays <= 0) return 0;
        return purchaseDate.addDays(durationDays).toJulianDay() - effectiveToday().toJulianDay();
    }
};
