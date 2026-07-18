#include "db/Database.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QUuid>
#include <QSet>
#include <QDebug>
#include <QSqlError>

bool Database::open(const QString& path) {
    // Use a unique connection name instead of the default one, so that opening
    // multiple Database instances in the same process (e.g. in tests) doesn't
    // silently steal each other's connection.
    m_connectionName = QUuid::createUuid().toString();
    m_dbPath = path;

    auto db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    db.setDatabaseName(path);
    if (!db.open()) return false;

    createSchema();
    return true;
}

void Database::close() {
    if (!QSqlDatabase::contains(m_connectionName)) return;
    QSqlDatabase::database(m_connectionName).close();
    QSqlDatabase::removeDatabase(m_connectionName);
}

void Database::createSchema() {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec(
        "CREATE TABLE IF NOT EXISTS transactions ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "date TEXT NOT NULL,"
        "description TEXT NOT NULL,"
        "amount REAL NOT NULL,"
        "currency TEXT NOT NULL DEFAULT '',"
        "raw_line TEXT)"
    );

    query.exec(
        "CREATE TABLE IF NOT EXISTS subscriptions ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "merchant_name TEXT NOT NULL,"
        "amount REAL NOT NULL,"
        "currency TEXT NOT NULL DEFAULT 'RUB',"
        "owner_label TEXT NOT NULL DEFAULT '',"
        "period TEXT NOT NULL,"
        "last_seen TEXT,"
        "confirmed_by_user INTEGER DEFAULT 0,"
        "purchase_date TEXT,"
        "duration_days INTEGER DEFAULT 0)"
    );

    query.exec(
        "CREATE TABLE IF NOT EXISTS categories ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL UNIQUE)"
    );

    query.exec(
        "CREATE TABLE IF NOT EXISTS subscription_categories ("
        "subscription_id INTEGER NOT NULL,"
        "category_id INTEGER NOT NULL,"
        "PRIMARY KEY(subscription_id, category_id))"
    );

    query.exec(
        "CREATE TABLE IF NOT EXISTS reminder_log ("
        "subscription_id INTEGER NOT NULL,"
        "milestone_days INTEGER NOT NULL,"
        "PRIMARY KEY(subscription_id, milestone_days))"
    );

    // CREATE TABLE IF NOT EXISTS above only helps on a fresh database — it won't
    // add columns to tables created by an older version of the app. Bring existing
    // databases up to date so inserts referencing new columns don't fail silently.
    migrateSubscriptionsTable();
    migrateTransactionsTable();
}

void Database::migrateTransactionsTable() {
    QSqlQuery pragma(QSqlDatabase::database(m_connectionName));
    pragma.exec("PRAGMA table_info(transactions)");

    QSet<QString> existingColumns;
    while (pragma.next()) {
        existingColumns.insert(pragma.value(1).toString());
    }

    if (existingColumns.contains("currency")) return;

    QSqlQuery alter(QSqlDatabase::database(m_connectionName));
    alter.exec("ALTER TABLE transactions ADD COLUMN currency TEXT NOT NULL DEFAULT ''");
}

void Database::migrateSubscriptionsTable() {
    QSqlQuery pragma(QSqlDatabase::database(m_connectionName));
    pragma.exec("PRAGMA table_info(subscriptions)");

    QSet<QString> existingColumns;
    while (pragma.next()) {
        existingColumns.insert(pragma.value(1).toString());
    }

    struct ColumnDef { const char* name; const char* definition; };
    static const ColumnDef expectedColumns[] = {
        {"currency", "TEXT NOT NULL DEFAULT 'RUB'"},
        {"owner_label", "TEXT NOT NULL DEFAULT ''"},
        {"purchase_date", "TEXT"},
        {"duration_days", "INTEGER DEFAULT 0"},
    };

    for (const auto& column : expectedColumns) {
        if (existingColumns.contains(column.name)) continue;

        QSqlQuery alter(QSqlDatabase::database(m_connectionName));
        alter.exec(QString("ALTER TABLE subscriptions ADD COLUMN %1 %2").arg(column.name, column.definition));
    }
}

void Database::insertTransaction(const Transaction& t) {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(
        "INSERT INTO transactions (date, description, amount, currency, raw_line) "
        "VALUES (:date, :description, :amount, :currency, :raw_line)"
    );
    query.bindValue(":date", t.date.toString(Qt::ISODate));
    query.bindValue(":description", t.description);
    query.bindValue(":amount", t.amount);
    query.bindValue(":currency", t.currency.isNull() ? QString("") : t.currency);
    query.bindValue(":raw_line", t.rawLine);
    query.exec();
}

bool Database::existsTransaction(const QDate& date, const QString& description, double amount) const {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(
        "SELECT 1 FROM transactions WHERE date = :date AND description = :description AND amount = :amount LIMIT 1"
    );
    query.bindValue(":date", date.toString(Qt::ISODate));
    query.bindValue(":description", description);
    query.bindValue(":amount", amount);
    query.exec();
    return query.next();
}

QVector<Transaction> Database::allTransactions() const {
    QVector<Transaction> result;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec("SELECT id, date, description, amount, currency, raw_line FROM transactions");
    while (query.next()) {
        Transaction t;
        t.id = query.value(0).toInt();
        t.date = QDate::fromString(query.value(1).toString(), Qt::ISODate);
        t.description = query.value(2).toString();
        t.amount = query.value(3).toDouble();
        t.currency = query.value(4).toString();
        t.rawLine = query.value(5).toString();
        result.push_back(t);
    }
    return result;
}

bool Database::findSubscription(const QString& merchantName, double amount, const QString& ownerLabel, Subscription& out) const {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(
        "SELECT id, merchant_name, amount, currency, owner_label, period, last_seen, confirmed_by_user, purchase_date, duration_days "
        "FROM subscriptions WHERE merchant_name = :merchant AND amount = :amount AND owner_label = :owner"
    );
    query.bindValue(":merchant", merchantName);
    query.bindValue(":amount", amount);
    query.bindValue(":owner", ownerLabel);
    query.exec();

    if (!query.next()) return false;

    out.id = query.value(0).toInt();
    out.merchantName = query.value(1).toString();
    out.amount = query.value(2).toDouble();
    out.currency = query.value(3).toString();
    out.ownerLabel = query.value(4).toString();
    out.period = query.value(5).toString();
    out.lastSeen = QDate::fromString(query.value(6).toString(), Qt::ISODate);
    out.confirmedByUser = query.value(7).toInt() != 0;
    out.purchaseDate = QDate::fromString(query.value(8).toString(), Qt::ISODate);
    out.durationDays = query.value(9).toInt();
    return true;
}

int Database::insertSubscription(const Subscription& s) {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(
        "INSERT INTO subscriptions (merchant_name, amount, currency, owner_label, period, last_seen, confirmed_by_user, purchase_date, duration_days) "
        "VALUES (:merchant, :amount, :currency, :owner, :period, :last_seen, :confirmed, :purchase_date, :duration_days)"
    );
    query.bindValue(":merchant", s.merchantName);
    query.bindValue(":amount", s.amount);
    query.bindValue(":currency", s.currency);
    // A default-constructed (never-assigned) QString is "null", not just empty —
    // SubscriptionDetector never sets ownerLabel, and QSqlQuery binds a null
    // QString as SQL NULL, which violates owner_label's NOT NULL constraint and
    // silently fails the whole insert. Coerce null to a real empty string.
    query.bindValue(":owner", s.ownerLabel.isNull() ? QString("") : s.ownerLabel);
    query.bindValue(":period", s.period);
    query.bindValue(":last_seen", s.lastSeen.toString(Qt::ISODate));
    query.bindValue(":confirmed", s.confirmedByUser ? 1 : 0);
    query.bindValue(":purchase_date", s.purchaseDate.toString(Qt::ISODate));
    query.bindValue(":duration_days", s.durationDays);

    if (!query.exec()) {
        qWarning() << "Database::insertSubscription failed:" << query.lastError().text();
        return -1;
    }

    return query.lastInsertId().toInt();
}

void Database::updateSubscriptionById(int id, const Subscription& s) {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(
        "UPDATE subscriptions SET merchant_name = :merchant, amount = :amount, currency = :currency, "
        "owner_label = :owner, period = :period, last_seen = :last_seen, confirmed_by_user = :confirmed, "
        "purchase_date = :purchase_date, duration_days = :duration_days WHERE id = :id"
    );
    query.bindValue(":id", id);
    query.bindValue(":merchant", s.merchantName);
    query.bindValue(":amount", s.amount);
    query.bindValue(":currency", s.currency);
    query.bindValue(":owner", s.ownerLabel.isNull() ? QString("") : s.ownerLabel);
    query.bindValue(":period", s.period);
    query.bindValue(":last_seen", s.lastSeen.toString(Qt::ISODate));
    query.bindValue(":confirmed", s.confirmedByUser ? 1 : 0);
    query.bindValue(":purchase_date", s.purchaseDate.toString(Qt::ISODate));
    query.bindValue(":duration_days", s.durationDays);

    if (!query.exec()) {
        qWarning() << "Database::updateSubscriptionById failed:" << query.lastError().text();
    }
}

void Database::deleteSubscription(int id) {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("DELETE FROM subscriptions WHERE id = :id");
    query.bindValue(":id", id);
    query.exec();
}

QVector<Subscription> Database::allSubscriptions() const {
    QVector<Subscription> result;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec("SELECT id, merchant_name, amount, currency, owner_label, period, last_seen, confirmed_by_user, purchase_date, duration_days FROM subscriptions");
    while (query.next()) {
        Subscription s;
        s.id = query.value(0).toInt();
        s.merchantName = query.value(1).toString();
        s.amount = query.value(2).toDouble();
        s.currency = query.value(3).toString();
        s.ownerLabel = query.value(4).toString();
        s.period = query.value(5).toString();
        s.lastSeen = QDate::fromString(query.value(6).toString(), Qt::ISODate);
        s.confirmedByUser = query.value(7).toInt() != 0;
        s.purchaseDate = QDate::fromString(query.value(8).toString(), Qt::ISODate);
        s.durationDays = query.value(9).toInt();
        result.push_back(s);
    }
    return result;
}

int Database::getOrCreateCategory(const QString& name) {
    QSqlQuery select(QSqlDatabase::database(m_connectionName));
    select.prepare("SELECT id FROM categories WHERE name = :name");
    select.bindValue(":name", name);
    select.exec();
    if (select.next()) return select.value(0).toInt();

    QSqlQuery insert(QSqlDatabase::database(m_connectionName));
    insert.prepare("INSERT INTO categories (name) VALUES (:name)");
    insert.bindValue(":name", name);
    insert.exec();
    return insert.lastInsertId().toInt();
}

QVector<Category> Database::allCategories() const {
    QVector<Category> result;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec("SELECT id, name FROM categories ORDER BY name");
    while (query.next()) {
        Category c;
        c.id = query.value(0).toInt();
        c.name = query.value(1).toString();
        result.push_back(c);
    }
    return result;
}

void Database::setSubscriptionCategories(int subscriptionId, const QVector<int>& categoryIds) {
    QSqlQuery del(QSqlDatabase::database(m_connectionName));
    del.prepare("DELETE FROM subscription_categories WHERE subscription_id = :id");
    del.bindValue(":id", subscriptionId);
    del.exec();

    for (int categoryId : categoryIds) {
        QSqlQuery insert(QSqlDatabase::database(m_connectionName));
        insert.prepare("INSERT INTO subscription_categories (subscription_id, category_id) VALUES (:sub, :cat)");
        insert.bindValue(":sub", subscriptionId);
        insert.bindValue(":cat", categoryId);
        insert.exec();
    }
}

void Database::renameCategory(int id, const QString& newName) {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("UPDATE categories SET name = :name WHERE id = :id");
    query.bindValue(":name", newName);
    query.bindValue(":id", id);
    query.exec();
}

void Database::deleteCategory(int id) {
    QSqlQuery deleteLinks(QSqlDatabase::database(m_connectionName));
    deleteLinks.prepare("DELETE FROM subscription_categories WHERE category_id = :id");
    deleteLinks.bindValue(":id", id);
    deleteLinks.exec();

    QSqlQuery deleteCategory(QSqlDatabase::database(m_connectionName));
    deleteCategory.prepare("DELETE FROM categories WHERE id = :id");
    deleteCategory.bindValue(":id", id);
    deleteCategory.exec();
}

void Database::clearAllData() {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec("DELETE FROM subscription_categories");
    query.exec("DELETE FROM categories");
    query.exec("DELETE FROM subscriptions");
    query.exec("DELETE FROM transactions");
    query.exec("DELETE FROM reminder_log");
}

bool Database::wasReminderSent(int subscriptionId, int milestoneDays) const {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT 1 FROM reminder_log WHERE subscription_id = :sub AND milestone_days = :milestone");
    query.bindValue(":sub", subscriptionId);
    query.bindValue(":milestone", milestoneDays);
    query.exec();
    return query.next();
}

void Database::markReminderSent(int subscriptionId, int milestoneDays) {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("INSERT OR IGNORE INTO reminder_log (subscription_id, milestone_days) VALUES (:sub, :milestone)");
    query.bindValue(":sub", subscriptionId);
    query.bindValue(":milestone", milestoneDays);
    query.exec();
}

QVector<Category> Database::categoriesForSubscription(int subscriptionId) const {
    QVector<Category> result;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(
        "SELECT c.id, c.name FROM categories c "
        "JOIN subscription_categories sc ON sc.category_id = c.id "
        "WHERE sc.subscription_id = :id ORDER BY c.name"
    );
    query.bindValue(":id", subscriptionId);
    query.exec();
    while (query.next()) {
        Category c;
        c.id = query.value(0).toInt();
        c.name = query.value(1).toString();
        result.push_back(c);
    }
    return result;
}
