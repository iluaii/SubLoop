#include <QtTest>
#include "import/CsvParser.h"

class TestCsvParser : public QObject {
    Q_OBJECT
private slots:
    void parsesValidCsv();
};

void TestCsvParser::parsesValidCsv() {
    QTemporaryFile file;
    QVERIFY(file.open());
    file.write("date,description,amount\n2026-01-15,Netflix,15.99\n2026-02-15,Netflix,15.99\n");
    file.close();

    CsvParser parser;
    const auto transactions = parser.parse(file.fileName());

    QCOMPARE(transactions.size(), 2);
    QCOMPARE(transactions[0].description, QString("Netflix"));
    QCOMPARE(transactions[0].amount, 15.99);
}

QTEST_MAIN(TestCsvParser)
#include "test_CsvParser.moc"
