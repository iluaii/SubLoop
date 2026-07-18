#pragma once
#include <QVector>
#include "model/Transaction.h"
#include "model/Subscription.h"

class SubscriptionDetector {
public:
    // Groups transactions by merchant + amount and flags
    // recurring patterns (same amount, ~monthly interval) as subscriptions.
    QVector<Subscription> detect(const QVector<Transaction>& transactions) const;
};
