#pragma once
#include <QString>
#include <QVector>
#include "model/Transaction.h"
#include "model/Subscription.h"
#include "model/Category.h"

class Database {
public:
    bool open(const QString& path);

    void insertTransaction(const Transaction& t);
    bool existsTransaction(const QDate& date, const QString& description, double amount) const;
    QVector<Transaction> allTransactions() const;

    // Always inserts a new row and returns its id. Callers that want to avoid duplicates
    // should check findSubscription() first and ask the user before calling this.
    int insertSubscription(const Subscription& s);
    void updateSubscriptionById(int id, const Subscription& s);
    bool findSubscription(const QString& merchantName, double amount, const QString& ownerLabel, Subscription& out) const;
    QVector<Subscription> allSubscriptions() const;
    void deleteSubscription(int id);

    // Categories are user-defined tags a subscription can belong to (many-to-many).
    int getOrCreateCategory(const QString& name);
    QVector<Category> allCategories() const;
    void renameCategory(int id, const QString& newName);
    void deleteCategory(int id);
    void setSubscriptionCategories(int subscriptionId, const QVector<int>& categoryIds);
    QVector<Category> categoriesForSubscription(int subscriptionId) const;

    // File path this database was opened from, needed for export/import (the settings
    // page copies the underlying SQLite file directly rather than going row by row).
    QString path() const { return m_dbPath; }
    void close();

    // Wipes every table. Used by the "delete all data" setting; callers are
    // responsible for confirming with the user before calling this.
    void clearAllData();

    // Reminder de-duplication: each (subscription, milestone) pair fires at most
    // once, since the renewal date doesn't change on its own between checks.
    bool wasReminderSent(int subscriptionId, int milestoneDays) const;
    void markReminderSent(int subscriptionId, int milestoneDays);

private:
    void createSchema();
    void migrateSubscriptionsTable();
    void migrateTransactionsTable();

    QString m_connectionName;
    QString m_dbPath;
};
