#pragma once
#include <QString>
#include <QVector>
#include <functional>
#include "model/Transaction.h"

class Database;

class StatementImporter {
public:
    explicit StatementImporter(Database& db);

    // Called for each transaction that already exists in the database (same date,
    // description and amount). Return true to import it anyway as a separate entry,
    // false to skip it. If left unset, duplicates are skipped by default.
    using DuplicateResolver = std::function<bool(const Transaction&)>;
    void setDuplicateResolver(DuplicateResolver resolver);

    // Detects file format and delegates to the right parser,
    // then persists results into the database.
    int importFile(const QString& filePath);

private:
    Database& m_db;
    DuplicateResolver m_duplicateResolver;
};
