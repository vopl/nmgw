#pragma once
#include <QAbstractListModel>
#include "bridge.hpp"

namespace entry::gui
{
    class BridgesModel
        : public QAbstractListModel
    {
        Q_OBJECT
        Q_PROPERTY (int count READ rowCount NOTIFY countChanged)

    public:
        explicit BridgesModel(QObject *parent = nullptr);
        ~BridgesModel();

        int rowCount(const QModelIndex& parent = QModelIndex()) const override;
        QHash<int, QByteArray> roleNames() const override;
        QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

        bool moveRows(const QModelIndex &sourceParent, int sourceRow, int count, const QModelIndex &destinationParent, int destinationChild) override;
        Q_INVOKABLE void move(int srcIndex, int dstIndex, int count);

    signals:
        void countChanged();

    private:
        QList<Bridge*> _list;
    };
}
