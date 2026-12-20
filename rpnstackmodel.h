#pragma once

#include <QAbstractListModel>
#include <QVector>

class RpnStackModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        ValueRole = Qt::UserRole + 1
    };
    Q_ENUM(Roles)

    enum NumberFormat {
        Scientific = 0,
        Engineering = 1,
        Simple = 2
    };
    Q_ENUM(NumberFormat)

    explicit RpnStackModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // --- ENGINE API ---
    bool has(int n) const;
    void push(double v);
    bool pop(double &v);
    bool peek(int offset, double &v) const;
    bool dupTop();
    bool swapTop();
    bool rollDown();
    bool rollUp();
    bool dropTop();
    void clearAll();
    
    QVector<double> snapshot() const { return m_stack; }
    void restore(const QVector<double>& s);

    // --- QML API ---
    Q_INVOKABLE void removeAt(int row);
    Q_INVOKABLE bool moveUp(int row);
    Q_INVOKABLE bool moveDown(int row);
    Q_INVOKABLE bool setValueAt(int row, const QString &text);

    // --- STATIC PARSER ---
    static double parseInput(const QString &text, bool *ok = nullptr);

    // --- FORMATTING ---
    void setNumberFormat(int mode, int precision);
    QString formatValue(double v) const;

private:
    QVector<double> m_stack; // TOP = index 0

    NumberFormat m_mode = Scientific;
    int m_precision = 6;
};