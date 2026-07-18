#include "detect/SubscriptionDetector.h"
#include <QMap>
#include <QPair>
#include <algorithm>

namespace {

// Tolerance windows around common billing cycles. A subscription's gaps between
// consecutive charges must consistently fall within one of these ranges.
bool isRegularInterval(int days, QString& periodOut) {
    if (days >= 25 && days <= 35) { periodOut = "monthly"; return true; }
    if (days >= 80 && days <= 100) { periodOut = "quarterly"; return true; }
    if (days >= 350 && days <= 380) { periodOut = "yearly"; return true; }
    return false;
}

}

QVector<Subscription> SubscriptionDetector::detect(const QVector<Transaction>& transactions) const {
    // Group by (description, amount, currency); a real subscription must
    // additionally show a consistent gap between charges, not just repeat the
    // same amount — and a $15.99 charge shouldn't be lumped in with an
    // unrelated ₽15.99 one just because the numbers happen to match.
    QMap<QPair<QString, double>, QVector<Transaction>> groups;
    for (const auto& t : transactions) {
        // Folding currency into the description half of the key keeps the existing
        // QPair<QString, double> shape without introducing a three-part key type.
        groups[{t.description + "|" + t.currency, t.amount}].push_back(t);
    }

    QVector<Subscription> result;
    for (auto it = groups.constBegin(); it != groups.constEnd(); ++it) {
        auto group = it.value();
        if (group.size() < 3) continue;

        std::sort(group.begin(), group.end(), [](const Transaction& a, const Transaction& b) {
            return a.date < b.date;
        });

        QString period;
        bool regular = true;
        for (int i = 1; i < group.size(); ++i) {
            const int gapDays = group[i - 1].date.daysTo(group[i].date);
            QString thisPeriod;
            if (!isRegularInterval(gapDays, thisPeriod)) {
                regular = false;
                break;
            }
            if (period.isEmpty()) {
                period = thisPeriod;
            } else if (period != thisPeriod) {
                regular = false;
                break;
            }
        }
        if (!regular) continue;

        // Split the "description|currency" composite key back apart. rsplit-style
        // index (not indexOf) since a merchant description could itself contain "|".
        const QString& compositeKey = it.key().first;
        const int separatorIndex = compositeKey.lastIndexOf('|');

        Subscription s;
        s.merchantName = separatorIndex >= 0 ? compositeKey.left(separatorIndex) : compositeKey;
        s.currency = separatorIndex >= 0 ? compositeKey.mid(separatorIndex + 1) : QString();
        s.amount = it.key().second;
        s.period = period;
        s.lastSeen = group.last().date;
        result.push_back(s);
    }

    return result;
}
