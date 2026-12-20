#include <QtTest>
#include <QLocale>
#include <cmath>
#include <limits>

#include "rpnengine.h"
#include "rpnstackmodel.h"

class TestRpnEngine : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Use C locale for deterministic decimal-point assertions across environments.
        QLocale::setDefault(QLocale::c());
    }

    void parseInput_data()
    {
        QTest::addColumn<QString>("input");
        QTest::addColumn<bool>("expectedOk");
        QTest::addColumn<double>("expectedVal");

        QTest::newRow("integer") << "42" << true << 42.0;
        QTest::newRow("decimal-dot") << "3.14" << true << 3.14;
        QTest::newRow("decimal-comma") << "3,14" << true << 3.14;
        QTest::newRow("negative") << "-12.5" << true << -12.5;
        QTest::newRow("sci-star") << "1.5 * 10^3" << true << 1500.0;
        QTest::newRow("sci-star-comma") << "2,5*10^-2" << true << 0.025;
        QTest::newRow("nbsp-space") << QString("1 000") << true << 1000.0;
        QTest::newRow("empty") << "   " << false << 0.0;
        QTest::newRow("invalid") << "abc" << false << 0.0;
        QTest::newRow("overflow") << "1e500" << false << 0.0;
    }

    void parseInput()
    {
        QFETCH(QString, input);
        QFETCH(bool, expectedOk);
        QFETCH(double, expectedVal);

        bool ok = false;
        const double val = RpnStackModel::parseInput(input, &ok);
        QCOMPARE(ok, expectedOk);
        if (expectedOk) {
            QVERIFY(std::abs(val - expectedVal) < 1e-12);
        }
    }

    void formatValueSpecials()
    {
        RpnStackModel model;
        QCOMPARE(model.formatValue(std::numeric_limits<double>::quiet_NaN()), QStringLiteral("NaN"));
        QCOMPARE(model.formatValue(std::numeric_limits<double>::infinity()), QStringLiteral("Inf"));
        QCOMPARE(model.formatValue(-std::numeric_limits<double>::infinity()), QStringLiteral("-Inf"));
        QCOMPARE(model.formatValue(0.0), QStringLiteral("0"));
        QCOMPARE(model.formatValue(-0.0), QStringLiteral("0"));
    }

    void formatValueModes()
    {
        RpnStackModel model;
        model.setNumberFormat(RpnStackModel::Scientific, 4);
        QCOMPARE(model.formatValue(1234.0), QStringLiteral("1.234 * 10^3"));
        QCOMPARE(model.formatValue(5.0), QStringLiteral("5")); // omits * 10^0

        model.setNumberFormat(RpnStackModel::Engineering, 4);
        QCOMPARE(model.formatValue(12345.0), QStringLiteral("12.345 * 10^3"));
        QCOMPARE(model.formatValue(0.0012), QStringLiteral("1.2 * 10^-3"));

        model.setNumberFormat(RpnStackModel::Simple, 6);
        QCOMPARE(model.formatValue(42.5), QStringLiteral("42.5"));
    }

    void basicArithmeticAndErrors()
    {
        RpnEngine engine;
        QVERIFY(engine.enter("3"));
        QVERIFY(engine.enter("4"));
        engine.add();
        QCOMPARE(engine.topAsString(), QStringLiteral("7"));

        QVERIFY(engine.enter("5"));
        engine.mul();
        QCOMPARE(engine.topAsString(), QStringLiteral("35"));

        QSignalSpy errorSpy(&engine, &RpnEngine::errorOccurred);
        QVERIFY(engine.enter("0"));
        engine.div();
        QCOMPARE(errorSpy.count(), 1);
        QCOMPARE(engine.stackModel()->rowCount(), 2); // stack untouched on div-by-zero

        engine.root();
        QCOMPARE(errorSpy.count(), 2);
        QCOMPARE(engine.stackModel()->rowCount(), 2); // stack untouched on 0-degree root
    }

    void overflowDoesNotMutateStack()
    {
        RpnEngine engine;
        QVERIFY(engine.enter("1e308"));
        QVERIFY(engine.enter("1e308"));
        const int undoBefore = engine.canUndo() ? 1 : 0;
        QVERIFY(undoBefore == 1);

        QSignalSpy errorSpy(&engine, &RpnEngine::errorOccurred);
        engine.add();
        QCOMPARE(errorSpy.count(), 1);
        QCOMPARE(engine.stackModel()->rowCount(), 2);
    }

    void undoRedoStackOps()
    {
        RpnEngine engine;
        QVERIFY(engine.enter("10"));
        QVERIFY(engine.enter("20"));
        QVERIFY(engine.enter("30"));
        QCOMPARE(engine.stackModel()->rowCount(), 3);

        QVERIFY(engine.moveStackDown(0));
        QCOMPARE(engine.topAsString(), QStringLiteral("20"));

        engine.undo();
        QCOMPARE(engine.topAsString(), QStringLiteral("30"));

        engine.redo();
        QCOMPARE(engine.topAsString(), QStringLiteral("20"));

        QVERIFY(engine.removeStackAt(0));
        QCOMPARE(engine.stackModel()->rowCount(), 2);
        QCOMPARE(engine.topAsString(), QStringLiteral("30"));

        engine.undo();
        QCOMPARE(engine.stackModel()->rowCount(), 3);
        QCOMPARE(engine.topAsString(), QStringLiteral("20"));

        QVERIFY(engine.modifyStackValue(0, "99"));
        QCOMPARE(engine.topAsString(), QStringLiteral("99"));
        engine.undo();
        QCOMPARE(engine.topAsString(), QStringLiteral("20"));
    }

    void historyIsCapped()
    {
        RpnEngine engine;
        for (int i = 0; i < 250; ++i) {
            QVERIFY(engine.enter(QString::number(i)));
        }
        const QStringList lines = engine.property("historyText").toString().split('\n');
        QVERIFY(lines.size() <= 200);
    }
};

QTEST_MAIN(TestRpnEngine)
#include "tst_rpnengine.moc"
