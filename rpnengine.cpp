#include "rpnengine.h"
#include <QLocale>
#include <cmath>
#include <numbers>
#include <QSettings>
#include <QClipboard>
#include <QGuiApplication>

QString RpnEngine::topAsString() const
{
    if (!m_model.has(1)) return QStringLiteral("-");
    return m_model.data(m_model.index(0), RpnStackModel::ValueRole).toString();
}

RpnEngine::RpnEngine(QObject *parent) : QObject(parent) {
    m_model.setNumberFormat(m_formatMode, m_precision);
}

// --- HISTORY & ERRORS ---

void RpnEngine::appendHistoryLine(const QString &line)
{
    constexpr int kMaxHistoryLines = 200;

    if (m_historyText.isEmpty()) {
        m_historyText = line;
    } else {
        // Newest on top
        m_historyText = line + '\n' + m_historyText;
        QStringList lines = m_historyText.split('\n');
        if (lines.size() > kMaxHistoryLines) {
            lines = lines.first(kMaxHistoryLines);
            m_historyText = lines.join('\n');
        }
    }
    m_history.prepend(line, kMaxHistoryLines);
    emit historyTextChanged();
}

void RpnEngine::clearHistory()
{
    if (m_historyText.isEmpty()) return; 
    saveState();
    m_history.clear();
    m_historyText.clear();
    emit historyTextChanged();
}

bool RpnEngine::pushHistoryResult(int row)
{
    const QString result = m_history.resultTextAt(row);
    if (result.isEmpty()) return false;
    return enter(result);
}

bool RpnEngine::copyToClipboard(int row) const
{
    if (row < 0 || row >= m_model.rowCount()) return false;
    QClipboard *cb = QGuiApplication::clipboard();
    if (!cb) return false;
    const QString val = m_model.data(m_model.index(row), RpnStackModel::ValueRole).toString();
    cb->setText(val);
    return true;
}

bool RpnEngine::pasteFromClipboard()
{
    const QClipboard *cb = QGuiApplication::clipboard();
    if (!cb) return false;
    const QString text = cb->text().trimmed();
    if (text.isEmpty()) return false;
    return enter(text);
}

void RpnEngine::setLastX(double x)
{
    const bool changed = !m_hasLastX || (m_lastX != x);
    m_lastX = x;
    m_hasLastX = true;
    if (changed) emit lastXChanged();
}

void RpnEngine::error(const QString &msg)
{
    appendHistoryLine(QString("ERR: %1").arg(msg));
    emit errorOccurred(msg);
}

bool RpnEngine::require(int n)
{
    if (!m_model.has(n)) {
        error(QString("Not enough arguments on stack (need %1).").arg(n));
        return false;
    }
    return true;
}

bool RpnEngine::pop2(double &a, double &b)
{
    if (!require(2)) return false;
    if (!m_model.pop(b)) return false;
    if (!m_model.pop(a)) return false;
    return true;
}

// --- CORE OPS ---

bool RpnEngine::enter(const QString &text)
{
    bool ok = false;
    // Use unified parser
    const double v = RpnStackModel::parseInput(text, &ok, m_numberBase);

    if (!ok) {
        if (!text.trimmed().isEmpty()) {
            error("Invalid number.");
        }
        return false;
    }
    
    saveState();
    m_model.push(v);
    appendHistoryLine(QString("push %1").arg(text.trimmed()));
    return true;
}

void RpnEngine::add()
{
    if (!require(2)) return;
    double a = 0.0, b = 0.0;
    m_model.peek(1, a);
    m_model.peek(0, b);
    const double result = a + b;
    if (!std::isfinite(result)) {
        error("Overflow / invalid result.");
        return;
    }
    saveState();
    pop2(a, b);
    setLastX(b);
    m_model.push(result);
    appendHistoryLine(QString("%1 %2 + -> %3").arg(m_model.formatValue(a), m_model.formatValue(b), topAsString()));
}

void RpnEngine::sub()
{
    if (!require(2)) return;
    double a = 0.0, b = 0.0;
    m_model.peek(1, a);
    m_model.peek(0, b);
    const double result = a - b;
    if (!std::isfinite(result)) {
        error("Overflow / invalid result.");
        return;
    }
    saveState();
    pop2(a, b);
    setLastX(b);
    m_model.push(result);
    appendHistoryLine(QString("%1 %2 - -> %3").arg(m_model.formatValue(a), m_model.formatValue(b), topAsString()));
}

void RpnEngine::mul()
{
    if (!require(2)) return;
    double a = 0.0, b = 0.0;
    m_model.peek(1, a);
    m_model.peek(0, b);
    const double result = a * b;
    if (!std::isfinite(result)) {
        error("Overflow / invalid result.");
        return;
    }
    saveState();
    pop2(a, b);
    setLastX(b);
    m_model.push(result);
    appendHistoryLine(QString("%1 %2 * -> %3").arg(m_model.formatValue(a), m_model.formatValue(b), topAsString()));
}

void RpnEngine::div()
{
    if (!require(2)) return;
    double a = 0.0, b = 0.0;
    m_model.peek(1, a);
    m_model.peek(0, b);
    if (b == 0.0) {
        error("Division by zero.");
        return;
    }
    const double result = a / b;
    if (!std::isfinite(result)) {
        error("Overflow / invalid result.");
        return;
    }
    saveState();
    pop2(a, b);
    setLastX(b);
    m_model.push(result);
    appendHistoryLine(QString("%1 %2 / -> %3").arg(m_model.formatValue(a), m_model.formatValue(b), topAsString()));
}

void RpnEngine::pow()
{
    if (!require(2)) return;
    double a = 0.0, b = 0.0;
    m_model.peek(1, a);
    m_model.peek(0, b);
    const double result = std::pow(a, b);
    if (!std::isfinite(result)) {
        error("Invalid power result.");
        return;
    }
    saveState();
    pop2(a, b);
    setLastX(b);
    m_model.push(result);
    appendHistoryLine(QString("%1 %2 pow -> %3").arg(m_model.formatValue(a), m_model.formatValue(b), topAsString()));
}

void RpnEngine::root()
{
    if (!require(2)) return;
    double base = 0.0, degree = 0.0;
    m_model.peek(1, base);
    m_model.peek(0, degree);

    if (degree == 0.0) {
        error("Root degree cannot be 0.");
        return;
    }
    const double result = std::pow(base, 1.0 / degree);
    if (!std::isfinite(result)) {
        error("Invalid root result.");
        return;
    }

    saveState();
    pop2(base, degree);
    setLastX(degree);
    m_model.push(result);
    appendHistoryLine(QString("%2 %1 root -> %3").arg(m_model.formatValue(base), m_model.formatValue(degree), topAsString()));
}

void RpnEngine::sin()
{
    if (!require(1)) return;
    double x = 0.0;
    m_model.peek(0, x);
    const double result = std::sin(x);
    if (!std::isfinite(result)) {
        error("Invalid sin result.");
        return;
    }
    saveState();
    m_model.pop(x);
    setLastX(x);
    m_model.push(result);
    appendHistoryLine(QString("sin(%1) -> %2").arg(m_model.formatValue(x), topAsString()));
}

void RpnEngine::cos()
{
    if (!require(1)) return;
    double x = 0.0;
    m_model.peek(0, x);
    const double result = std::cos(x);
    if (!std::isfinite(result)) {
        error("Invalid cos result.");
        return;
    }
    saveState();
    m_model.pop(x);
    setLastX(x);
    m_model.push(result);
    appendHistoryLine(QString("cos(%1) -> %2").arg(m_model.formatValue(x), topAsString()));
}

void RpnEngine::neg()
{
    if (!require(1)) return;
    saveState();
    double x; m_model.pop(x);
    setLastX(x);
    m_model.push(-x);
    appendHistoryLine(QString("neg(%1) -> %2").arg(m_model.formatValue(x), topAsString()));
}

void RpnEngine::reciprocal()
{
    if (!require(1)) return;
    double x = 0.0;
    m_model.peek(0, x);
    if (x == 0.0) {
        error("Division by zero (1/x).");
        return;
    }
    const double result = 1.0 / x;
    if (!std::isfinite(result)) {
        error("Overflow / invalid result (1/x).");
        return;
    }
    saveState();
    m_model.pop(x);
    setLastX(x);
    m_model.push(result);
    appendHistoryLine(QString("1/%1 -> %2").arg(m_model.formatValue(x), topAsString()));
}

void RpnEngine::dup()
{
    if (!m_model.has(1)) { error("Empty stack (dup)."); return; }
    saveState();
    m_model.dupTop();
    appendHistoryLine(QString("dup -> %1").arg(topAsString()));
}

void RpnEngine::swap()
{
    if (!require(2)) return;
    saveState();
    m_model.swapTop();
    appendHistoryLine(QString("swap -> %1").arg(topAsString()));
}

void RpnEngine::rollDown()
{
    if (!require(2)) return;
    saveState();
    m_model.rollDown();
    appendHistoryLine(QString("roll↓ -> %1").arg(topAsString()));
}

void RpnEngine::rollUp()
{
    if (!require(2)) return;
    saveState();
    m_model.rollUp();
    appendHistoryLine(QString("roll↑ -> %1").arg(topAsString()));
}

void RpnEngine::pushLastX()
{
    if (!m_hasLastX) {
        error("No LASTx value yet.");
        return;
    }
    saveState();
    m_model.push(m_lastX);
    appendHistoryLine(QString("LASTx -> %1").arg(topAsString()));
}

QString RpnEngine::lastXDisplay() const
{
    if (!m_hasLastX) return QString();
    return m_model.formatValue(m_lastX);
}

QVariantList RpnEngine::memorySummary() const
{
    QVariantList result;
    result.reserve(kMemorySlots);
    for (int i = 0; i < kMemorySlots; ++i) {
        QVariantMap entry;
        entry.insert(QStringLiteral("index"), i);
        entry.insert(QStringLiteral("hasValue"), m_memorySet[i]);
        entry.insert(QStringLiteral("display"), m_memorySet[i] ? m_model.formatValue(m_memoryValues[i]) : QStringLiteral("empty"));
        result.push_back(entry);
    }
    return result;
}

void RpnEngine::sumStack()
{
    if (!require(1)) return;
    const QVector<double> snap = m_model.snapshot();
    double sum = 0.0;
    for (double v : snap) sum += v;
    if (!std::isfinite(sum)) {
        error("Overflow / invalid sum result.");
        return;
    }
    saveState();
    setLastX(snap.first());
    m_model.clearAll();
    m_model.push(sum);
    appendHistoryLine(QStringLiteral("sum(%1 items) -> %2").arg(snap.size()).arg(topAsString()));
}

void RpnEngine::avgStack()
{
    if (!require(1)) return;
    const QVector<double> snap = m_model.snapshot();
    double sum = 0.0;
    for (double v : snap) sum += v;
    const double avg = sum / static_cast<double>(snap.size());
    if (!std::isfinite(avg)) {
        error("Overflow / invalid avg result.");
        return;
    }
    saveState();
    setLastX(snap.first());
    m_model.clearAll();
    m_model.push(avg);
    appendHistoryLine(QStringLiteral("avg(%1 items) -> %2").arg(snap.size()).arg(topAsString()));
}

void RpnEngine::minStack()
{
    if (!require(1)) return;
    const QVector<double> snap = m_model.snapshot();
    double best = snap.first();
    for (double v : snap) {
        if (v < best) best = v;
    }
    saveState();
    setLastX(snap.first());
    m_model.clearAll();
    m_model.push(best);
    appendHistoryLine(QStringLiteral("min(%1 items) -> %2").arg(snap.size()).arg(topAsString()));
}

void RpnEngine::maxStack()
{
    if (!require(1)) return;
    const QVector<double> snap = m_model.snapshot();
    double best = snap.first();
    for (double v : snap) {
        if (v > best) best = v;
    }
    saveState();
    setLastX(snap.first());
    m_model.clearAll();
    m_model.push(best);
    appendHistoryLine(QStringLiteral("max(%1 items) -> %2").arg(snap.size()).arg(topAsString()));
}

bool RpnEngine::storeMemory(int slot)
{
    if (slot < 0 || slot >= kMemorySlots) return false;
    if (!require(1)) return false;
    double v = 0.0;
    m_model.peek(0, v);
    m_memoryValues[slot] = v;
    m_memorySet[slot] = true;
    emit memoryChanged();
    appendHistoryLine(QStringLiteral("STO M%1 -> %2").arg(slot).arg(m_model.formatValue(v)));
    return true;
}

bool RpnEngine::recallMemory(int slot)
{
    if (slot < 0 || slot >= kMemorySlots) return false;
    if (!m_memorySet[slot]) {
        error(QStringLiteral("Memory slot M%1 is empty.").arg(slot));
        return false;
    }
    saveState();
    m_model.push(m_memoryValues[slot]);
    appendHistoryLine(QStringLiteral("RCL M%1 -> %2").arg(slot).arg(topAsString()));
    return true;
}

void RpnEngine::clearMemory(int slot)
{
    if (slot < 0 || slot >= kMemorySlots) return;
    if (!m_memorySet[slot]) return;
    m_memoryValues[slot] = 0.0;
    m_memorySet[slot] = false;
    emit memoryChanged();
    appendHistoryLine(QStringLiteral("CLR M%1").arg(slot));
}

void RpnEngine::clearAllMemory()
{
    bool any = false;
    for (int i = 0; i < kMemorySlots; ++i) {
        if (m_memorySet[i]) any = true;
        m_memoryValues[i] = 0.0;
        m_memorySet[i] = false;
    }
    if (!any) return;
    emit memoryChanged();
    appendHistoryLine(QStringLiteral("CLR all memory"));
}

void RpnEngine::drop()
{
    if (!m_model.has(1)) { error("Empty stack (drop)."); return; }
    saveState();
    m_model.dropTop();
    appendHistoryLine("drop");
}

void RpnEngine::clearAll()
{
    if (!m_model.has(1)) return;
    saveState();
    m_model.clearAll();
    appendHistoryLine("clear");
}

void RpnEngine::pushPi()
{
    saveState();
    m_model.push(std::numbers::pi);
    appendHistoryLine(QString("push pi -> %1").arg(topAsString()));
}

void RpnEngine::pushE()
{
    saveState();
    m_model.push(std::numbers::e);
    appendHistoryLine(QString("push e -> %1").arg(topAsString()));
}

void RpnEngine::pushConstant(const QString &name)
{
    double value = 0.0;
    if (name == QStringLiteral("c")) value = 299792458.0;            // m/s (exact)
    else if (name == QStringLiteral("h")) value = 6.62607015e-34;    // J*s (exact)
    else if (name == QStringLiteral("G")) value = 6.67430e-11;       // m^3/(kg*s^2)
    else if (name == QStringLiteral("NA")) value = 6.02214076e23;    // mol^-1 (exact)
    else if (name == QStringLiteral("kB")) value = 1.380649e-23;     // J/K (exact)
    else if (name == QStringLiteral("g")) value = 9.80665;           // m/s^2 (exact)
    else {
        error(QStringLiteral("Unknown constant: %1").arg(name));
        return;
    }

    saveState();
    m_model.push(value);
    appendHistoryLine(QStringLiteral("push %1 -> %2").arg(name, topAsString()));
}

bool RpnEngine::modifyStackValue(int row, const QString &text)
{
    if (row < 0 || row >= m_model.rowCount())
        return false;

    bool ok = false;
    RpnStackModel::parseInput(text, &ok, m_numberBase);
    if (!ok)
        return false;

    const QModelIndex idx = m_model.index(row);
    const QString oldValue = m_model.data(idx, RpnStackModel::ValueRole).toString();

    saveState();
    if (!m_model.setValueAt(row, text)) {
        if (!m_undoStack.isEmpty()) {
            m_undoStack.pop_back();
            emit canUndoChanged();
        }
        return false;
    }

    const QString newValue = m_model.data(idx, RpnStackModel::ValueRole).toString();
    appendHistoryLine(QStringLiteral("%1 edit -> %2").arg(oldValue, newValue));
    return true;
}

bool RpnEngine::removeStackAt(int row)
{
    if (row < 0 || row >= m_model.rowCount())
        return false;

    const QString removedValue = m_model.data(m_model.index(row), RpnStackModel::ValueRole).toString();
    saveState();
    m_model.removeAt(row);
    appendHistoryLine(QStringLiteral("remove #%1 (%2)").arg(row + 1).arg(removedValue));
    return true;
}

bool RpnEngine::moveStackUp(int row)
{
    if (row <= 0 || row >= m_model.rowCount())
        return false;

    const QString value = m_model.data(m_model.index(row), RpnStackModel::ValueRole).toString();
    saveState();
    if (!m_model.moveUp(row)) {
        if (!m_undoStack.isEmpty()) {
            m_undoStack.pop_back();
            emit canUndoChanged();
        }
        return false;
    }
    appendHistoryLine(QStringLiteral("move #%1 -> #%2 (%3)").arg(row + 1).arg(row).arg(value));
    return true;
}

bool RpnEngine::moveStackDown(int row)
{
    if (row < 0 || row >= m_model.rowCount() - 1)
        return false;

    const QString value = m_model.data(m_model.index(row), RpnStackModel::ValueRole).toString();
    saveState();
    if (!m_model.moveDown(row)) {
        if (!m_undoStack.isEmpty()) {
            m_undoStack.pop_back();
            emit canUndoChanged();
        }
        return false;
    }
    appendHistoryLine(QStringLiteral("move #%1 -> #%2 (%3)").arg(row + 1).arg(row + 2).arg(value));
    return true;
}

// --- STATE & SETTINGS ---

void RpnEngine::setFormatMode(int mode)
{
    if (mode < 0 || mode > 2) return;
    if (m_formatMode == mode) return;
    m_formatMode = mode;
    emit formatModeChanged();
    m_model.setNumberFormat(m_formatMode, m_precision);
    emit lastXChanged();
    emit memoryChanged();
}

void RpnEngine::setPrecision(int p)
{
    if (p < 0) p = 0; else if (p > 17) p = 17;
    if (m_precision == p) return;
    m_precision = p;
    emit precisionChanged();
    m_model.setNumberFormat(m_formatMode, m_precision);
    emit lastXChanged();
    emit memoryChanged();
}

void RpnEngine::setNumberBase(int base)
{
    if (base < 0 || base > 3) return;
    if (m_numberBase == base) return;
    m_numberBase = base;
    emit numberBaseChanged();
    m_model.setNumberBase(m_numberBase);
    emit lastXChanged();
    emit memoryChanged();
}

void RpnEngine::setAlwaysOnTop(bool onTop)
{
    if (m_alwaysOnTop == onTop) return;
    m_alwaysOnTop = onTop;
    emit alwaysOnTopChanged();
}

void RpnEngine::setThemeMode(int mode)
{
    if (mode < 0 || mode > 2) return;
    if (m_themeMode == mode) return;
    m_themeMode = mode;
    emit themeModeChanged();
}

void RpnEngine::setStackRatio(double ratio)
{
    const double clamped = qBound(0.05, ratio, 0.95);
    if (qFuzzyCompare(m_stackRatio, clamped)) return;
    m_stackRatio = clamped;
    emit stackRatioChanged();
}

void RpnEngine::setWindowX(int x)
{
    if (m_windowX == x) return;
    m_windowX = x;
    emit windowGeometryChanged();
}

void RpnEngine::setWindowY(int y)
{
    if (m_windowY == y) return;
    m_windowY = y;
    emit windowGeometryChanged();
}

void RpnEngine::setWindowWidth(int w)
{
    const int clamped = qBound(320, w, 800);
    if (m_windowWidth == clamped) return;
    m_windowWidth = clamped;
    emit windowGeometryChanged();
}

void RpnEngine::setWindowHeight(int h)
{
    const int clamped = qBound(540, h, 1200);
    if (m_windowHeight == clamped) return;
    m_windowHeight = clamped;
    emit windowGeometryChanged();
}

void RpnEngine::saveState()
{
    m_undoStack.push_back(captureState());
    if (!m_redoStack.isEmpty()) {
        m_redoStack.clear();
        emit canRedoChanged();
    }
    if (m_undoStack.size() > 100) m_undoStack.removeFirst();
    emit canUndoChanged();
}

void RpnEngine::undo()
{
    if (m_undoStack.isEmpty()) return;
    m_redoStack.push_back(captureState());
    restoreState(m_undoStack.takeLast());
    emit canUndoChanged();
    emit canRedoChanged();
}

void RpnEngine::redo()
{
    if (m_redoStack.isEmpty()) return;
    m_undoStack.push_back(captureState());
    restoreState(m_redoStack.takeLast());
    emit canUndoChanged();
    emit canRedoChanged();
}

RpnEngine::EngineState RpnEngine::captureState() const
{
    return { m_model.snapshot(), m_historyText, m_lastX, m_hasLastX };
}

void RpnEngine::restoreState(const EngineState &s)
{
    m_model.restore(s.stack);
    m_historyText = s.historyText;
    if (m_historyText.isEmpty()) {
        m_history.clear();
    } else {
        m_history.setLines(m_historyText.split('\n'));
    }
    const bool lastXDidChange = (m_hasLastX != s.hasLastX) || (m_lastX != s.lastX);
    m_lastX = s.lastX;
    m_hasLastX = s.hasLastX;
    if (lastXDidChange) emit lastXChanged();
    emit historyTextChanged();
}

void RpnEngine::saveSessionState() const
{
    QSettings s("marek2001", "RpnCalcQuick");
    const QVector<double> snap = m_model.snapshot();
    QVariantList list;
    for (double v : snap) list.push_back(v);
    s.setValue("session/stack", list);
    s.setValue("session/historyText", m_historyText);
    s.setValue("session/formatMode", m_formatMode);
    s.setValue("session/precision", m_precision);
    s.setValue("session/numberBase", m_numberBase);
    s.setValue("session/lastX", m_lastX);
    s.setValue("session/hasLastX", m_hasLastX);

    QVariantList memVals;
    QVariantList memFlags;
    for (int i = 0; i < kMemorySlots; ++i) {
        memVals.push_back(m_memoryValues[i]);
        memFlags.push_back(m_memorySet[i]);
    }
    s.setValue("session/memoryValues", memVals);
    s.setValue("session/memorySet", memFlags);

    s.setValue("ui/alwaysOnTop", m_alwaysOnTop);
    s.setValue("ui/themeMode", m_themeMode);
    s.setValue("ui/stackRatio", m_stackRatio);
    s.setValue("ui/windowX", m_windowX);
    s.setValue("ui/windowY", m_windowY);
    s.setValue("ui/windowWidth", m_windowWidth);
    s.setValue("ui/windowHeight", m_windowHeight);
}

void RpnEngine::loadSessionState()
{
    QSettings s("marek2001", "RpnCalcQuick");
    setFormatMode(s.value("session/formatMode", m_formatMode).toInt());
    setPrecision(s.value("session/precision", m_precision).toInt());
    setNumberBase(s.value("session/numberBase", m_numberBase).toInt());
    setAlwaysOnTop(s.value("ui/alwaysOnTop", m_alwaysOnTop).toBool());
    setThemeMode(s.value("ui/themeMode", m_themeMode).toInt());
    setStackRatio(s.value("ui/stackRatio", m_stackRatio).toDouble());
    setWindowX(s.value("ui/windowX", m_windowX).toInt());
    setWindowY(s.value("ui/windowY", m_windowY).toInt());
    setWindowWidth(s.value("ui/windowWidth", m_windowWidth).toInt());
    setWindowHeight(s.value("ui/windowHeight", m_windowHeight).toInt());

    const QVariantList list = s.value("session/stack").toList();
    QVector<double> snap;
    for (const QVariant &item : list) snap.push_back(item.toDouble());
    m_model.restore(snap);

    const QVariantList memVals = s.value("session/memoryValues").toList();
    const QVariantList memFlags = s.value("session/memorySet").toList();
    for (int i = 0; i < kMemorySlots; ++i) {
        m_memoryValues[i] = (i < memVals.size()) ? memVals[i].toDouble() : 0.0;
        m_memorySet[i] = (i < memFlags.size()) ? memFlags[i].toBool() : false;
    }
    emit memoryChanged();

    const bool hasLastX = s.value("session/hasLastX", false).toBool();
    const double lastX = s.value("session/lastX", 0.0).toDouble();
    const bool lastXDidChange = (m_hasLastX != hasLastX) || (m_lastX != lastX);
    m_hasLastX = hasLastX;
    m_lastX = lastX;
    if (lastXDidChange) emit lastXChanged();

    m_historyText = s.value("session/historyText", "").toString();
    if (m_historyText.isEmpty()) {
        m_history.clear();
    } else {
        m_history.setLines(m_historyText.split('\n'));
    }
    emit historyTextChanged();
}

bool RpnEngine::isKde() const
{
    // Get Linux environment variable
    QByteArray desktop = qgetenv("XDG_CURRENT_DESKTOP");
    // Check if contains "KDE" (e.g. "KDE", "Ubuntu:KDE", "KDE Plasma")
    return desktop.contains("KDE");
}