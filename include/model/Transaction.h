#pragma once
#include <QString>
#include <QDate>

struct Transaction {
    int id = -1;
    QDate date;
    QString description;
    double amount = 0.0;
    // Empty means the source (e.g. a CSV without a currency column) didn't say —
    // callers should fall back to the user's default currency setting in that case.
    QString currency;
    QString rawLine;
};
