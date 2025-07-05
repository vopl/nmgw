#include "talk.hpp"
#include <QCoreApplication>

namespace gate::gui
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Talk::Talk()
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Talk::~Talk()
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Talk::closing()
    {
        QCoreApplication::quit();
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
}
