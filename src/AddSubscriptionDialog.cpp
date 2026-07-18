#include "AddSubscriptionDialog.h"
#include "db/Database.h"
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QSpinBox>
#include <QLabel>
#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QSettings>
#include <QIcon>
#include "i18n.h"
#include "Theme.h"

AddSubscriptionDialog::AddSubscriptionDialog(
    Database& db, QWidget* parent, const Subscription& prefill, const QVector<int>& prefillCategoryIds
) : QDialog(parent), m_db(db) {
    setWindowTitle(translate(prefill.id != -1 ? "dialog_edit_subscription" : "dialog_add_subscription"));
    m_prefillPeriod = prefill.period;
    m_result.id = prefill.id;

    m_nameEdit = new QLineEdit(prefill.merchantName, this);
    m_ownerLabelEdit = new QLineEdit(prefill.ownerLabel, this);
    m_ownerLabelEdit->setPlaceholderText(currentLanguage() == "en" ? "optional — username or email" : "необязательно — юзернейм или email");

    m_amountEdit = new QDoubleSpinBox(this);
    m_amountEdit->setRange(0.0, 1'000'000.0);
    m_amountEdit->setDecimals(2);
    m_amountEdit->setValue(prefill.amount);

    m_currencyEdit = new QComboBox(this);
    m_currencyEdit->addItems({"RUB", "USD", "UAH"});
    m_currencyEdit->setCurrentText(prefill.currency.isEmpty() ? "RUB" : prefill.currency);

    const QDate defaultPurchaseDate = prefill.purchaseDate.isValid()
        ? prefill.purchaseDate
        : (prefill.lastSeen.isValid() ? prefill.lastSeen : QDate::currentDate());
    m_purchaseDateEdit = new QDateEdit(defaultPurchaseDate, this);
    m_purchaseDateEdit->setCalendarPopup(true);
    m_purchaseDateEdit->setDisplayFormat(QSettings().value("dateFormat", "dd.MM.yyyy").toString());

    m_durationEdit = new QSpinBox(this);
    m_durationEdit->setRange(1, 3650);
    m_durationEdit->setValue(prefill.durationDays > 0 ? prefill.durationDays : 30);

    m_daysRemainingLabel = new QLabel(this);

    // A subscription can belong to any number of user-defined categories, so this
    // is a checkable list rather than a single dropdown.
    m_categoryList = new QListWidget(this);
    m_categoryList->setMaximumHeight(120);
    for (const auto& category : m_db.allCategories()) {
        auto* item = new QListWidgetItem(category.name, m_categoryList);
        item->setData(Qt::UserRole, category.id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(prefillCategoryIds.contains(category.id) ? Qt::Checked : Qt::Unchecked);
    }

    m_newCategoryEdit = new QLineEdit(this);
    m_newCategoryEdit->setPlaceholderText(translate("new_category_name"));
    auto* addCategoryButton = new QPushButton(this);
    // An accent-filled circle (same look as the FAB) rather than plain text, so
    // it stays visible regardless of theme — a transparent text button here was
    // easy to miss against the background.
    addCategoryButton->setIcon(QIcon(":/icons/plus.svg"));
    addCategoryButton->setIconSize(QSize(14, 14));
    addCategoryButton->setFixedSize(32, 32);
    addCategoryButton->setStyleSheet(
        QString(
            "QPushButton { background-color: %1; border: none; border-radius: 16px; }"
            "QPushButton:hover { background-color: %2; }"
        )
            .arg(currentTheme().accent)
            .arg(currentTheme().accentHover)
    );
    addCategoryButton->setFocusPolicy(Qt::NoFocus);
    connect(addCategoryButton, &QPushButton::clicked, this, &AddSubscriptionDialog::onAddCategoryClicked);

    auto* newCategoryRow = new QHBoxLayout;
    newCategoryRow->addWidget(m_newCategoryEdit);
    newCategoryRow->addWidget(addCategoryButton);

    auto* form = new QFormLayout;
    form->addRow(translate("field_name"), m_nameEdit);
    form->addRow(translate("field_owner"), m_ownerLabelEdit);
    form->addRow(translate("field_amount"), m_amountEdit);
    form->addRow(translate("field_currency"), m_currencyEdit);
    form->addRow(translate("field_purchase_date"), m_purchaseDateEdit);
    form->addRow(translate("field_duration"), m_durationEdit);
    form->addRow(translate("categories"), m_categoryList);
    form->addRow("", newCategoryRow);

    auto* continueButton = new QPushButton(translate("continue"), this);
    continueButton->setObjectName("primaryButton");
    continueButton->setFocusPolicy(Qt::NoFocus);
    connect(continueButton, &QPushButton::clicked, this, &AddSubscriptionDialog::onContinueClicked);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(m_daysRemainingLabel);
    layout->addWidget(continueButton);
}

void AddSubscriptionDialog::onAddCategoryClicked() {
    const QString name = m_newCategoryEdit->text().trimmed();
    if (name.isEmpty()) return;

    const int categoryId = m_db.getOrCreateCategory(name);

    for (int i = 0; i < m_categoryList->count(); ++i) {
        if (m_categoryList->item(i)->data(Qt::UserRole).toInt() == categoryId) {
            m_categoryList->item(i)->setCheckState(Qt::Checked);
            m_newCategoryEdit->clear();
            return;
        }
    }

    auto* item = new QListWidgetItem(name, m_categoryList);
    item->setData(Qt::UserRole, categoryId);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    item->setCheckState(Qt::Checked);
    m_newCategoryEdit->clear();
}

QVector<int> AddSubscriptionDialog::selectedCategoryIds() const {
    QVector<int> result;
    for (int i = 0; i < m_categoryList->count(); ++i) {
        const auto* item = m_categoryList->item(i);
        if (item->checkState() == Qt::Checked) {
            result.push_back(item->data(Qt::UserRole).toInt());
        }
    }
    return result;
}

void AddSubscriptionDialog::onContinueClicked() {
    if (m_nameEdit->text().trimmed().isEmpty() || m_amountEdit->value() <= 0.0) {
        QMessageBox::warning(this, translate("fill_fields_title"), translate("fill_fields_body"));
        return;
    }

    const int existingId = m_result.id;
    m_result = Subscription{};
    m_result.id = existingId;
    m_result.merchantName = m_nameEdit->text();
    m_result.ownerLabel = m_ownerLabelEdit->text();
    m_result.amount = m_amountEdit->value();
    m_result.currency = m_currencyEdit->currentText();
    m_result.purchaseDate = m_purchaseDateEdit->date();
    m_result.durationDays = m_durationEdit->value();
    m_result.confirmedByUser = true;
    m_result.period = m_prefillPeriod.isEmpty() ? "manual" : m_prefillPeriod;
    m_result.lastSeen = m_result.purchaseDate;

    const int daysLeft = m_result.daysRemaining();
    const bool isEnglish = currentLanguage() == "en";
    if (daysLeft >= 0) {
        m_daysRemainingLabel->setText(
            isEnglish ? QString("%1 days remaining").arg(daysLeft) : QString("Осталось дней: %1").arg(daysLeft)
        );
    } else {
        m_daysRemainingLabel->setText(
            isEnglish ? QString("Expired %1 days ago").arg(-daysLeft) : QString("Истекло %1 дней назад").arg(-daysLeft)
        );
    }

    accept();
}
