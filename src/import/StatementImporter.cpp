#include "import/StatementImporter.h"
#include "import/CsvParser.h"
#include "db/Database.h"

StatementImporter::StatementImporter(Database& db) : m_db(db) {}

void StatementImporter::setDuplicateResolver(DuplicateResolver resolver) {
    m_duplicateResolver = std::move(resolver);
}

int StatementImporter::importFile(const QString& filePath) {
    CsvParser parser;
    const auto transactions = parser.parse(filePath);

    int imported = 0;
    for (const auto& t : transactions) {
        const bool isDuplicate = m_db.existsTransaction(t.date, t.description, t.amount);

        if (isDuplicate) {
            const bool importAnyway = m_duplicateResolver && m_duplicateResolver(t);
            if (!importAnyway) continue;
        }

        m_db.insertTransaction(t);
        ++imported;
    }

    return imported;
}
