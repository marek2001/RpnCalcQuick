#pragma once
#include <QObject>
#include <QList>
#include <QLocale>

#include "rpnstackmodel.h"
#include "rpnhistorymodel.h"

class RpnEngine : public QObject
{
    Q_OBJECT
    Q_PROPERTY(RpnStackModel* stackModel READ stackModel CONSTANT)
    Q_PROPERTY(int formatMode READ formatMode WRITE setFormatMode NOTIFY formatModeChanged)
    Q_PROPERTY(int precision READ precision WRITE setPrecision NOTIFY precisionChanged)
    Q_PROPERTY(int numberBase READ numberBase WRITE setNumberBase NOTIFY numberBaseChanged)
    Q_PROPERTY(RpnHistoryModel* historyModel READ historyModel CONSTANT)
    Q_PROPERTY(QString historyText READ historyText NOTIFY historyTextChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY canUndoChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY canRedoChanged)
    Q_PROPERTY(bool hasLastX READ hasLastX NOTIFY lastXChanged)
    Q_PROPERTY(QString lastXDisplay READ lastXDisplay NOTIFY lastXChanged)
    Q_PROPERTY(bool alwaysOnTop READ alwaysOnTop WRITE setAlwaysOnTop NOTIFY alwaysOnTopChanged)
    Q_PROPERTY(int themeMode READ themeMode WRITE setThemeMode NOTIFY themeModeChanged)
    Q_PROPERTY(double stackRatio READ stackRatio WRITE setStackRatio NOTIFY stackRatioChanged)
    Q_PROPERTY(int windowX READ windowX WRITE setWindowX NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowY READ windowY WRITE setWindowY NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowWidth READ windowWidth WRITE setWindowWidth NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowHeight READ windowHeight WRITE setWindowHeight NOTIFY windowGeometryChanged)
    Q_PROPERTY(QVariantList memorySummary READ memorySummary NOTIFY memoryChanged)
    Q_PROPERTY(QString decimalSeparator READ decimalSeparator CONSTANT)
    Q_PROPERTY(bool isKde READ isKde CONSTANT)
    
public:
    explicit RpnEngine(QObject *parent = nullptr);

    int formatMode() const { return m_formatMode; }
    int precision() const { return m_precision; }
    int numberBase() const { return m_numberBase; }
    QString historyText() const { return m_historyText; }
    bool hasLastX() const { return m_hasLastX; }
    QString lastXDisplay() const;
    bool alwaysOnTop() const { return m_alwaysOnTop; }
    int themeMode() const { return m_themeMode; }
    double stackRatio() const { return m_stackRatio; }
    int windowX() const { return m_windowX; }
    int windowY() const { return m_windowY; }
    int windowWidth() const { return m_windowWidth; }
    int windowHeight() const { return m_windowHeight; }
    QVariantList memorySummary() const;

    RpnStackModel* stackModel() { return &m_model; }
    RpnHistoryModel* historyModel() { return &m_history; }
    bool isKde() const;

    Q_INVOKABLE bool enter(const QString &text);

    // Binary operations
    Q_INVOKABLE void add();
    Q_INVOKABLE void sub();
    Q_INVOKABLE void mul();
    Q_INVOKABLE void div();
    Q_INVOKABLE void pow();
    Q_INVOKABLE void root(); // New: n-th root

    // Unary operations / Functions
    Q_INVOKABLE void sin();
    Q_INVOKABLE void cos();
    Q_INVOKABLE void neg();
    Q_INVOKABLE void reciprocal(); // New: 1/x

    // Stack ops
    Q_INVOKABLE void dup();
    Q_INVOKABLE void swap();
    Q_INVOKABLE void rollDown();
    Q_INVOKABLE void rollUp();
    Q_INVOKABLE void drop();
    Q_INVOKABLE void clearAll();
    Q_INVOKABLE void pushLastX();

    // Stack aggregations
    Q_INVOKABLE void sumStack();
    Q_INVOKABLE void avgStack();
    Q_INVOKABLE void minStack();
    Q_INVOKABLE void maxStack();

    // Memory registers (M0-M9)
    Q_INVOKABLE bool storeMemory(int slot);
    Q_INVOKABLE bool recallMemory(int slot);
    Q_INVOKABLE void clearMemory(int slot);
    Q_INVOKABLE void clearAllMemory();

    // Constants
    Q_INVOKABLE void pushPi();
    Q_INVOKABLE void pushE();
    Q_INVOKABLE void pushConstant(const QString &name);

    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE bool pushHistoryResult(int row);
    Q_INVOKABLE bool copyToClipboard(int row = 0) const;
    Q_INVOKABLE bool pasteFromClipboard();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    bool canUndo() const { return !m_undoStack.isEmpty(); }
    bool canRedo() const { return !m_redoStack.isEmpty(); }

    Q_INVOKABLE void saveSessionState() const;
    Q_INVOKABLE void loadSessionState();
    QString topAsString() const;

    QString decimalSeparator() const { return QLocale::system().decimalPoint(); }

    Q_INVOKABLE bool modifyStackValue(int row, const QString &text);
    Q_INVOKABLE bool removeStackAt(int row);
    Q_INVOKABLE bool moveStackUp(int row);
    Q_INVOKABLE bool moveStackDown(int row);

signals:
    void errorOccurred(const QString &message);
    void formatModeChanged();
    void precisionChanged();
    void numberBaseChanged();
    void historyTextChanged();
    void canUndoChanged();
    void canRedoChanged();
    void lastXChanged();
    void alwaysOnTopChanged();
    void themeModeChanged();
    void stackRatioChanged();
    void windowGeometryChanged();
    void memoryChanged();

public slots:
    void setFormatMode(int mode);
    void setPrecision(int p);
    void setNumberBase(int base);
    void setAlwaysOnTop(bool onTop);
    void setThemeMode(int mode);
    void setStackRatio(double ratio);
    void setWindowX(int x);
    void setWindowY(int y);
    void setWindowWidth(int w);
    void setWindowHeight(int h);

private:
    static constexpr int kMemorySlots = 10;

    RpnStackModel m_model;
    RpnHistoryModel m_history;
    QString m_historyText;
    
    int m_formatMode = RpnStackModel::Simple;
    int m_precision  = 15;
    int m_numberBase = RpnStackModel::Decimal;
    double m_lastX = 0.0;
    bool m_hasLastX = false;
    bool m_alwaysOnTop = false;
    int m_themeMode = 0; // 0 = System, 1 = Light, 2 = Dark
    double m_stackRatio = 0.70;
    int m_windowX = -1;
    int m_windowY = -1;
    int m_windowWidth = 360;
    int m_windowHeight = 620;
    QVector<double> m_memoryValues = QVector<double>(kMemorySlots, 0.0);
    QVector<bool> m_memorySet = QVector<bool>(kMemorySlots, false);
    
    bool require(int n);
    void error(const QString &msg);
    bool pop2(double &a, double &b);
    void setLastX(double x);
    void appendHistoryLine(const QString &line);

    // Undo/Redo
    void saveState(); 
    struct EngineState {
        QVector<double> stack;
        QString historyText;
        double lastX;
        bool hasLastX;
    };
    EngineState captureState() const;
    void restoreState(const EngineState& s);
    QVector<EngineState> m_undoStack;
    QVector<EngineState> m_redoStack;
};