#include "bridge.hpp"

namespace entry::gui
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Bridge::Bridge()
    {
        _gateId = "gateId-"+QString::number(reinterpret_cast<std::intptr_t>(this));
        _endpoint = "endpoint-"+QString::number(reinterpret_cast<std::intptr_t>(this));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Bridge::~Bridge()
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QString Bridge::getGateId() const
    {
        return _gateId;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QString Bridge::getEndpoint() const
    {
        return _endpoint;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    bool Bridge::getEnabled() const
    {
        return _enabled;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    bool Bridge::getGateWorks() const
    {
        return _gateWorks;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    bool Bridge::getEndpointWorks() const
    {
        return _endpointWorks;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    int Bridge::getEndpointSessions() const
    {
        return _endpointSessions;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::setGateId(QString v)
    {
        if(_gateId != v)
        {
            _gateId = v;
            gateIdChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::setEndpoint(QString v)
    {
        if(_endpoint != v)
        {
            _endpoint = v;
            endpointChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::setEnabled(bool v)
    {
        if(_enabled != v)
        {
            _enabled = v;
            enabledChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::setGateWorks(bool v)
    {
        if(_gateWorks != v)
        {
            _gateWorks = v;
            gateWorksChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::setEndpointWorks(bool v)
    {
        if(_endpointWorks != v)
        {
            _endpointWorks = v;
            endpointWorksChanged();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::setEndpointSessions(int v)
    {
        if(_endpointSessions != v)
        {
            _endpointSessions = v;
            endpointSessionsChanged();
        }
    }
}
