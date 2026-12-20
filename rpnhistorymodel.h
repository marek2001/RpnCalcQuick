#pragma once
#include <QAbstractListModel>
#include <QStringList>

class RpnHistoryModel final : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        TextRole = Qt::UserRole + 1,
        IsErrorRole,
        ResultTextRole
    };
    Q_ENUM(Roles)

    explicit RpnHistoryModel(QObject *parent = nullptr);
    ~RpnHistoryModel() override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override {
        if (parent.isValid()) return 0;
        return m_items.size();
    }

    QVariant data(const QModelIndex &index, int role) const override {
        if (!index.isValid()) return {};
        const int row = index.row();
        if (row < 0 || row >= m_items.size()) return {};
        const QString &line = m_items[row];
        if (role == TextRole) return line;
        if (role == IsErrorRole) return line.startsWith(QStringLiteral("ERR:"));
        if (role == ResultTextRole) return extractResultText(line);
        return {};
    }

    QHash<int, QByteArray> roleNames() const override {
        return {
            { TextRole, "text" },
            { IsErrorRole, "isError" },
            { ResultTextRole, "resultText" }
        };
    }

    Q_INVOKABLE void clear() {
        beginResetModel();
        m_items.clear();
        endResetModel();
    }

    void add(const QString &line) {
        const int row = m_items.size();
        beginInsertRows(QModelIndex(), row, row);
        m_items.push_back(line);
        endInsertRows();
    }

    void prepend(const QString &line, int maxItems = 200) {
        beginInsertRows(QModelIndex(), 0, 0);
        m_items.prepend(line);
        endInsertRows();
        if (maxItems > 0 && m_items.size() > maxItems) {
            beginRemoveRows(QModelIndex(), maxItems, m_items.size() - 1);
            m_items = m_items.first(maxItems);
            endRemoveRows();
        }
    }

    void setLines(const QStringList &lines) {
        beginResetModel();
        m_items = lines;
        endResetModel();
    }

    QString resultTextAt(int row) const {
        if (row < 0 || row >= m_items.size()) return {};
        return extractResultText(m_items[row]);
    }

private:
    static QString extractResultText(const QString &line) {
        const int arrowIdx = line.lastIndexOf(QStringLiteral(" -> "));
        if (arrowIdx >= 0) {
            return line.mid(arrowIdx + 4).trimmed();
        }
        if (line.startsWith(QStringLiteral("push "))) {
            return line.mid(5).trimmed();
        }
        return {};
    }

    QStringList m_items;
};
