#pragma once
#include <QString>
#include <QVector>
#include "model/Transaction.h"

class CsvParser {
public:
    // Parses a generic CSV bank statement into raw transactions.
    // Column mapping is bank-specific and configured by StatementImporter.
    QVector<Transaction> parse(const QString& filePath) const;
};
