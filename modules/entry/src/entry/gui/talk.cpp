#include "talk.hpp"
#include <QCoreApplication>

namespace entry::gui
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Talk::Talk()
        : _bridgesModel{ new BridgesModel{this} }
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Talk::~Talk()
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::setRvzClient(RvzClient* rvzClient)
    {
        _bridgesModel->setRvzClient(rvzClient);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::storeBridges()
    {
        storeBridgesRequested();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::deleteBridge(int index)
    {

    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::closing()
    {
        QCoreApplication::quit();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QString Talk::getEntryId() const
    {
        return _entryId;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::setEntryId(const QString& value)
    {
        if(_entryId != value)
        {
            _entryId = value;
            entryIdChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QString Talk::getGateId() const
    {
        return _gateId;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::setGateId(const QString& value)
    {
        if(_gateId != value)
        {
            _gateId = value;
            gateIdChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QString Talk::getRendezvousHost() const
    {
        return _rendezvousHost;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::setRendezvousHost(const QString& value)
    {
        if(_rendezvousHost != value)
        {
            _rendezvousHost = value;
            rendezvousHostChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QString Talk::getRendezvousPort() const
    {
        return _rendezvousPort;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::setRendezvousPort(const QString& value)
    {
        if(_rendezvousPort != value)
        {
            _rendezvousPort = value;
            rendezvousPortChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QString Talk::getRendezvousConnectivity() const
    {
        return _rendezvousConnectivity;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::setRendezvousConnectivity(const QString& value)
    {
        if(_rendezvousConnectivity != value)
        {
            _rendezvousConnectivity = value;
            rendezvousConnectivityChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QStringList Talk::getGateIds() const
    {
        return _gateIds;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::setGateIds(const QStringList& value)
    {
        if(_gateIds != value)
        {
            _gateIds = value;
            gateIdsChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    BridgesModel* Talk::getBridgesModel() const
    {
        return _bridgesModel;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::resizeBridges(int count)
    {
        return _bridgesModel->resize(count);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QList<Bridge*> Talk::getBridges() const
    {
        return _bridgesModel->getList();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Bridge* Talk::addNewBridge()
    {
        return _bridgesModel->addNew();
    }
}
