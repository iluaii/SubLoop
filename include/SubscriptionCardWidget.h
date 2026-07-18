#pragma once
#include <QWidget>
#include <QStringList>
#include "model/Subscription.h"

class QLabel;

// One row in the subscription list: avatar, name, category/period/owner tags,
// next charge date and amount. The owner label (email/username) is masked with
// asterisks; clicking that specific field reveals it. Clicking anywhere else on
// the card opens it for editing.
class SubscriptionCardWidget : public QWidget {
    Q_OBJECT
public:
    explicit SubscriptionCardWidget(const Subscription& subscription, const QStringList& categoryNames, QWidget* parent = nullptr);

signals:
    void deleteRequested(int subscriptionId);
    void editRequested(Subscription subscription);

protected:
    void mousePressEvent(QMouseEvent* event) override;

private:
    Subscription m_subscription;
    QLabel* m_ownerLabel = nullptr;
    bool m_ownerRevealed = false;
};
