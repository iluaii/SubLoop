#include "import/CsvParser.h"
#include <QFile>
#include <QTextStream>

namespace {

// Bank statements come in a handful of common date formats depending on the bank
// and locale. Try each until one produces a valid date.
QDate parseFlexibleDate(const QString& raw) {
    static const char* formats[] = {
        "yyyy-MM-dd",
        "dd.MM.yyyy",
        "dd/MM/yyyy",
        "MM/dd/yyyy",
        "d.M.yyyy",
        "yyyy/MM/dd",
    };

    const QString trimmed = raw.trimmed();

    QDate date = QDate::fromString(trimmed, Qt::ISODate);
    if (date.isValid()) return date;

    for (const char* format : formats) {
        date = QDate::fromString(trimmed, format);
        if (date.isValid()) return date;
    }

    return QDate();
}

// Recognizes an optional 4th "Currency" column (common in bank exports). Returns
// empty if the column is missing or holds something we don't recognize, so the
// caller can fall back to the user's default currency instead of guessing.
QString parseCurrency(const QStringList& fields) {
    if (fields.size() < 4) return QString();

    const QString raw = fields[3].trimmed().toUpper();
    if (raw == "RUB" || raw == "USD" || raw == "UAH") return raw;
    return QString();
}

}

QVector<Transaction> CsvParser::parse(const QString& filePath) const {
    QVector<Transaction> result;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return result;

    QTextStream in(&file);
    bool firstLine = true;
    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (firstLine) {
            firstLine = false;
            continue; // skip header
        }
        if (line.trimmed().isEmpty()) continue;

        const QStringList fields = line.split(',');
        if (fields.size() < 3) continue;

        const QDate date = parseFlexibleDate(fields[0]);
        bool amountOk = false;
        const double amount = fields[2].trimmed().toDouble(&amountOk);

        // Skip rows we can't make sense of instead of silently inserting garbage
        // (an invalid date or a non-numeric amount that toDouble() would default to 0.0).
        if (!date.isValid() || !amountOk) continue;

        Transaction t;
        t.date = date;
        t.description = fields[1].trimmed();
        // Many bank exports record spending as negative numbers (a minus for money
        // leaving the account). Amount fields throughout the app (the spin box in
        // particular) only accept non-negative values, so store the magnitude —
        // direction doesn't matter for tracking a subscription's cost anyway.
        t.amount = qAbs(amount);
        t.currency = parseCurrency(fields);
        t.rawLine = line;
        result.push_back(t);
    }

    return result;
}
