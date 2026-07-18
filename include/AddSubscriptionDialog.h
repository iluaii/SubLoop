#pragma once
#include <QDialog>
#include <QVector>
#include "model/Subscription.h"
#include "model/Category.h"

class QLineEdit;
class QDoubleSpinBox;
class QDateEdit;
class QSpinBox;
class QLabel;
class QComboBox;
class QListWidget;
class Database;

// Lets the user create or review a subscription entry (name, amount, owner label,
// purchase date, duration in days, categories) either by hand or pre-filled from
// an import, so they always get a chance to adjust it before it's saved.
class AddSubscriptionDialog : public QDialog {
    Q_OBJECT
public:
    explicit AddSubscriptionDialog(
        Database& db,
        QWidget* parent = nullptr,
        const Subscription& prefill = Subscription{},
        const QVector<int>& prefillCategoryIds = {}
    );

    Subscription result() const { return m_result; }
    QVector<int> selectedCategoryIds() const;

private slots:
    void onContinueClicked();
    void onAddCategoryClicked();

private:
    Database& m_db;

    QLineEdit* m_nameEdit;
    QLineEdit* m_ownerLabelEdit;
    QDoubleSpinBox* m_amountEdit;
    QComboBox* m_currencyEdit;
    QDateEdit* m_purchaseDateEdit;
    QSpinBox* m_durationEdit;
    QLabel* m_daysRemainingLabel;
    QListWidget* m_categoryList;
    QLineEdit* m_newCategoryEdit;

    Subscription m_result;
    QString m_prefillPeriod;
};
