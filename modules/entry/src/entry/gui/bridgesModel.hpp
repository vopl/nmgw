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

        void setRvzClient(RvzClient* rvzClient);

        QList<Bridge*> getList() const;
        Bridge* addNew();
        void resize(int count);

        int rowCount(const QModelIndex& parent = QModelIndex()) const override;
        QHash<int, QByteArray> roleNames() const override;
        QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

        bool moveRows(const QModelIndex &sourceParent, int sourceRow, int count, const QModelIndex &destinationParent, int destinationChild) override;
        Q_INVOKABLE void move(int srcIndex, int dstIndex);
        bool removeRows(int row, int count, const QModelIndex &parent = QModelIndex()) override;
        Q_INVOKABLE void remove(int index);

    signals:
        void countChanged();

    private:
        RvzClient*      _rvzClient{};
        QList<Bridge*>  _list;
    };
}
