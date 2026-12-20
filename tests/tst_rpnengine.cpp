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
        QVERIFY(engine.historyModel()->rowCount() <= 200);
    }

    void swapRollAndLastX()
    {
        RpnEngine engine;
        QVERIFY(!engine.hasLastX());
        QVERIFY(engine.enter("1"));
        QVERIFY(engine.enter("2"));
        QVERIFY(engine.enter("3")); // stack: [3, 2, 1]

        engine.swap(); // [2, 3, 1]
        QCOMPARE(engine.topAsString(), QStringLiteral("2"));

        engine.rollDown(); // [3, 1, 2]
        QCOMPARE(engine.topAsString(), QStringLiteral("3"));

        engine.rollUp(); // [2, 3, 1]
        QCOMPARE(engine.topAsString(), QStringLiteral("2"));

        engine.add(); // 3 + 2 = 5, LASTx = 2, stack: [5, 1]
        QVERIFY(engine.hasLastX());
        QCOMPARE(engine.topAsString(), QStringLiteral("5"));

        engine.pushLastX(); // stack: [2, 5, 1]
        QCOMPARE(engine.topAsString(), QStringLiteral("2"));

        engine.undo();
        QCOMPARE(engine.topAsString(), QStringLiteral("5"));
    }

    void historyModelAndPushResult()
    {
        RpnEngine engine;
        QVERIFY(engine.enter("6"));
        QVERIFY(engine.enter("7"));
        engine.mul(); // newest history row: "6 7 * -> 42"
        QCOMPARE(engine.historyModel()->rowCount(), 3);
        const QModelIndex topIdx = engine.historyModel()->index(0);
        QCOMPARE(engine.historyModel()->data(topIdx, RpnHistoryModel::IsErrorRole).toBool(), false);
        QCOMPARE(engine.historyModel()->data(topIdx, RpnHistoryModel::ResultTextRole).toString(), QStringLiteral("42"));

        QVERIFY(engine.pushHistoryResult(0));
        QCOMPARE(engine.stackModel()->rowCount(), 2);
        QCOMPARE(engine.topAsString(), QStringLiteral("42"));
    }

    void uiPropertyBounds()
    {
        RpnEngine engine;
        engine.setStackRatio(5.0);
        QCOMPARE(engine.stackRatio(), 0.95);
        engine.setStackRatio(-1.0);
        QCOMPARE(engine.stackRatio(), 0.05);

        engine.setWindowWidth(100);
        QCOMPARE(engine.windowWidth(), 320);
        engine.setWindowHeight(2000);
        QCOMPARE(engine.windowHeight(), 1200);

        QVERIFY(!engine.alwaysOnTop());
        engine.setAlwaysOnTop(true);
        QVERIFY(engine.alwaysOnTop());

        QCOMPARE(engine.themeMode(), 0);
        engine.setThemeMode(2);
        QCOMPARE(engine.themeMode(), 2);
        engine.setThemeMode(99);
        QCOMPARE(engine.themeMode(), 2); // ignores invalid mode
    }

    void memoryRegisters()
    {
        RpnEngine engine;
        QSignalSpy errorSpy(&engine, &RpnEngine::errorOccurred);
        QVERIFY(!engine.recallMemory(0));
        QCOMPARE(errorSpy.count(), 1);

        QVERIFY(engine.enter("42"));
        QVERIFY(engine.storeMemory(3));
        engine.clearAll();
        QCOMPARE(engine.stackModel()->rowCount(), 0);

        QVERIFY(engine.recallMemory(3));
        QCOMPARE(engine.topAsString(), QStringLiteral("42"));

        const QVariantList summary = engine.memorySummary();
        QCOMPARE(summary.size(), 10);
        QVERIFY(summary[3].toMap().value("hasValue").toBool());
        QCOMPARE(summary[3].toMap().value("display").toString(), QStringLiteral("42"));

        engine.clearMemory(3);
        QVERIFY(!engine.memorySummary()[3].toMap().value("hasValue").toBool());

        QVERIFY(engine.storeMemory(0));
        QVERIFY(engine.storeMemory(1));
        engine.clearAllMemory();
        QVERIFY(!engine.memorySummary()[0].toMap().value("hasValue").toBool());
        QVERIFY(!engine.memorySummary()[1].toMap().value("hasValue").toBool());
    }

    void stackAggregations()
    {
        RpnEngine engine;
        QVERIFY(engine.enter("2"));
        QVERIFY(engine.enter("4"));
        QVERIFY(engine.enter("6"));
        QVERIFY(engine.enter("8"));

        engine.sumStack();
        QCOMPARE(engine.stackModel()->rowCount(), 1);
        QCOMPARE(engine.topAsString(), QStringLiteral("20"));
        QCOMPARE(engine.lastXDisplay(), QStringLiteral("8"));
        engine.undo();
        QCOMPARE(engine.stackModel()->rowCount(), 4);

        engine.avgStack();
        QCOMPARE(engine.topAsString(), QStringLiteral("5"));
        engine.undo();

        engine.minStack();
        QCOMPARE(engine.topAsString(), QStringLiteral("2"));
        engine.undo();

        engine.maxStack();
        QCOMPARE(engine.topAsString(), QStringLiteral("8"));
    }

    void physicsConstants()
    {
        RpnEngine engine;
        engine.setFormatMode(RpnStackModel::Simple);
        engine.pushConstant("g");
        QCOMPARE(engine.topAsString(), QStringLiteral("9.80665"));

        engine.pushConstant("c");
        QCOMPARE(engine.topAsString(), QStringLiteral("299792458"));

        QSignalSpy errorSpy(&engine, &RpnEngine::errorOccurred);
        engine.pushConstant("unknown");
        QCOMPARE(errorSpy.count(), 1);
    }

    void numberBaseModes()
    {
        // Explicit prefixes work regardless of current base
        bool ok = false;
        QCOMPARE(RpnStackModel::parseInput("0xFF", &ok), 255.0);
        QVERIFY(ok);
        QCOMPARE(RpnStackModel::parseInput("0b1010", &ok), 10.0);
        QVERIFY(ok);
        QCOMPARE(RpnStackModel::parseInput("0o77", &ok), 63.0);
        QVERIFY(ok);
        QCOMPARE(RpnStackModel::parseInput("-0x10", &ok), -16.0);
        QVERIFY(ok);

        // Active base parsing and display formatting
        RpnEngine engine;
        engine.setNumberBase(RpnStackModel::Hexadecimal);
        QVERIFY(engine.enter("2A"));
        QCOMPARE(engine.topAsString(), QStringLiteral("0x2A"));

        engine.setNumberBase(RpnStackModel::Binary);
        QCOMPARE(engine.topAsString(), QStringLiteral("0b101010"));
        QVERIFY(engine.enter("100"));
        QCOMPARE(engine.topAsString(), QStringLiteral("0b100"));

        engine.setNumberBase(RpnStackModel::Octal);
        QCOMPARE(engine.topAsString(), QStringLiteral("0o4"));
        QVERIFY(engine.enter("10"));
        QCOMPARE(engine.topAsString(), QStringLiteral("0o10"));

        engine.setNumberBase(RpnStackModel::Decimal);
        QCOMPARE(engine.topAsString(), QStringLiteral("8"));

        engine.sumStack(); // 42 + 4 + 8 = 54
        QCOMPARE(engine.topAsString(), QStringLiteral("54"));
    }
};

QTEST_MAIN(TestRpnEngine)
#include "tst_rpnengine.moc"
