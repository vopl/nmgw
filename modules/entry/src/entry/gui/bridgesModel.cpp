#include "bridgesModel.hpp"
#include "bridge.hpp"

namespace entry::gui
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    BridgesModel::BridgesModel(QObject* parent)
        : QAbstractListModel{parent}
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    BridgesModel::~BridgesModel()
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void BridgesModel::setRvzClient(RvzClient* rvzClient)
    {
        _rvzClient = rvzClient;
        for(Bridge* bridge : _list)
            bridge->setRvzClient(_rvzClient);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QList<Bridge*> BridgesModel::getList() const
    {
        return _list;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Bridge* BridgesModel::addNew()
    {
        beginInsertRows({}, 0, 0);
        _list.push_front(new Bridge);
        _list.front()->setRvzClient(_rvzClient);
        endInsertRows();
        return _list.front();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void BridgesModel::resize(int count)
    {
        while(_list.size() < count)
        {
            _list.push_back(new Bridge);
            _list.back()->setRvzClient(_rvzClient);
        }
        while(_list.size() > count)
        {
            delete _list.back();
            _list.pop_back();
        }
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
    void BridgesModel::move(int srcIndex, int dstIndex)
    {
        if(dstIndex > srcIndex)
            dstIndex += 1;
        moveRows({}, srcIndex, 1, {}, dstIndex);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    bool BridgesModel::removeRows(int row, int count, const QModelIndex &parent)
    {
        Q_ASSERT(1 == count);
        if(row >= _list.count())
            return false;
        beginRemoveRows(parent, row, row+count-1);
        delete _list[row];
        _list.remove(row);
        endRemoveRows();
        return true;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void BridgesModel::remove(int index)
    {
        removeRows(index, 1, {});
    }
}
