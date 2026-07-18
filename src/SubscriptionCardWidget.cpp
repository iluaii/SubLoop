#include "SubscriptionCardWidget.h"
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QSettings>
#include <QIcon>
#include <functional>
#include "Theme.h"
#include "i18n.h"

namespace {

QString maskOwnerLabel(const QString& owner) {
    if (owner.isEmpty()) return QString();
    return QStringLiteral("••••••");
}

QString periodSuffix(const QString& period) {
    if (period == "monthly") return "/ мес";
    if (period == "yearly") return "/ год";
    if (period == "quarterly") return "/ квартал";
    return QString();
}

QString currencySymbol(const QString& currency) {
    if (currency == "USD") return "$";
    if (currency == "UAH") return "₴";
    return "₽";
}

// A label that reacts to its own clicks instead of letting them bubble up to
// the card, so clicking the owner tag toggles its reveal instead of opening edit.
class ClickableLabel : public QLabel {
public:
    using QLabel::QLabel;
    std::function<void()> onClick;

protected:
    void mousePressEvent(QMouseEvent* event) override {
        if (onClick) onClick();
        event->accept();
    }
};

}

SubscriptionCardWidget::SubscriptionCardWidget(const Subscription& subscription, const QStringList& categoryNames, QWidget* parent)
    : QWidget(parent), m_subscription(subscription) {
    setCursor(Qt::PointingHandCursor);

    const auto& theme = currentTheme();

    auto* avatar = new QLabel(m_subscription.merchantName.left(1).toUpper(), this);
    avatar->setFixedSize(40, 40);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setStyleSheet(QString("background-color: %1; color: white; border-radius: 20px; font-weight: bold;").arg(theme.accent));

    auto* nameLabel = new QLabel(m_subscription.merchantName, this);
    nameLabel->setStyleSheet("font-weight: bold; font-size: 14px;");

    auto* tagsLayout = new QHBoxLayout;

    for (const auto& categoryName : categoryNames) {
        auto* categoryTag = new QLabel(categoryName, this);
        categoryTag->setStyleSheet(
            QString("background-color: %1; border-radius: 8px; padding: 2px 8px; color: %2;")
                .arg(theme.tagBackground)
                .arg(theme.textSecondary)
        );
        tagsLayout->addWidget(categoryTag);
    }

    auto* periodTag = new QLabel(m_subscription.period, this);
    periodTag->setStyleSheet(
        QString("border: 1px solid %1; border-radius: 8px; padding: 2px 8px; color: %1;").arg(theme.accent)
    );
    tagsLayout->addWidget(periodTag);

    if (!m_subscription.ownerLabel.isEmpty()) {
        auto* ownerLabel = new ClickableLabel(maskOwnerLabel(m_subscription.ownerLabel), this);
        ownerLabel->setStyleSheet(
            QString("border: 1px solid %1; border-radius: 8px; padding: 2px 8px; color: %2;")
                .arg(theme.border)
                .arg(theme.textSecondary)
        );
        ownerLabel->setCursor(Qt::PointingHandCursor);
        ownerLabel->onClick = [this, ownerLabel]() {
            m_ownerRevealed = !m_ownerRevealed;
            ownerLabel->setText(m_ownerRevealed ? m_subscription.ownerLabel : maskOwnerLabel(m_subscription.ownerLabel));
        };
        m_ownerLabel = ownerLabel;
        tagsLayout->addWidget(ownerLabel);
    }
    tagsLayout->addStretch();

    auto* nameColumn = new QVBoxLayout;
    nameColumn->addWidget(nameLabel);
    nameColumn->addLayout(tagsLayout);

    const QDate nextCharge = m_subscription.purchaseDate.isValid() && m_subscription.durationDays > 0
        ? m_subscription.purchaseDate.addDays(m_subscription.durationDays)
        : m_subscription.lastSeen;

    const QString dateFormat = QSettings().value("dateFormat", "dd.MM.yyyy").toString();
    auto* nextDateLabel = new QLabel(translate("next_charge") + ": " + nextCharge.toString(dateFormat), this);
    nextDateLabel->setStyleSheet(QString("color: %1;").arg(theme.textMuted));

    auto* amountLabel = new QLabel(
        QString("%1 %2 %3").arg(m_subscription.amount, 0, 'f', 0).arg(currencySymbol(m_subscription.currency)).arg(periodSuffix(m_subscription.period)),
        this
    );
    amountLabel->setStyleSheet("font-weight: bold; font-size: 14px;");
    amountLabel->setAlignment(Qt::AlignRight);

    auto* rightColumn = new QVBoxLayout;
    rightColumn->addWidget(nextDateLabel);
    rightColumn->addWidget(amountLabel);

    auto* deleteButton = new QPushButton(this);
    deleteButton->setIcon(QIcon(isLightTheme() ? ":/icons/close-light.svg" : ":/icons/close.svg"));
    deleteButton->setIconSize(QSize(14, 14));
    deleteButton->setFlat(true);
    deleteButton->setFixedSize(24, 24);
    deleteButton->setFocusPolicy(Qt::NoFocus);
    connect(deleteButton, &QPushButton::clicked, this, [this]() {
        emit deleteRequested(m_subscription.id);
    });

    auto* layout = new QHBoxLayout(this);
    layout->addWidget(avatar);
    layout->addLayout(nameColumn, 1);
    layout->addLayout(rightColumn);
    layout->addWidget(deleteButton);
}

void SubscriptionCardWidget::mousePressEvent(QMouseEvent* event) {
    emit editRequested(m_subscription);
    QWidget::mousePressEvent(event);
}
