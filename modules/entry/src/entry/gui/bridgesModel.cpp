#include "bridgesModel.hpp"
#include "bridge.hpp"

namespace entry::gui
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    BridgesModel::BridgesModel(QObject* parent)
        : QAbstractListModel{parent}
    {
        _list.push_back(new Bridge);
        _list.push_back(new Bridge);
        _list.push_back(new Bridge);
        _list.push_back(new Bridge);
        _list.push_back(new Bridge);
        _list.push_back(new Bridge);
        _list.push_back(new Bridge);
        _list.push_back(new Bridge);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    BridgesModel::~BridgesModel()
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    int BridgesModel::rowCount(const QModelIndex& parent) const
    {
        return _list.count();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QHash<int, QByteArray> BridgesModel::roleNames() const
    {
        QHash<int, QByteArray> roles;
        roles[0] = "data";
        return roles;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QVariant BridgesModel::data(const QModelIndex& index, int role) const
    {
        switch(role)
        {
        case 0:
            return QVariant::fromValue(_list[index.row()]);
        default:
            break;
        }
        return {};
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    bool BridgesModel::moveRows(const QModelIndex &sourceParent, int sourceRow, int count, const QModelIndex &destinationParent, int destinationChild)
    {
        Q_ASSERT(1 == count);
        if(!beginMoveRows(sourceParent, sourceRow, sourceRow+count-1, destinationParent, destinationChild))
            return false;
        _list.move(sourceRow, destinationChild > sourceRow ? destinationChild-count : destinationChild);
        endMoveRows();
        return true;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void BridgesModel::move(int srcIndex, int dstIndex, int count)
    {
        if(dstIndex > srcIndex)
            dstIndex += count;
        moveRows({}, srcIndex, count, {}, dstIndex);
    }
}
