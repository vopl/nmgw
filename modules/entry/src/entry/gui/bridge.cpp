#include "bridge.hpp"
#include <utils.hpp>
#include <QCoreApplication>
#include <future>

namespace entry::gui
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Bridge::Bridge()
    {
        auto updateState = [](const auto&&...){};
        _socks5Server.subscribeOnStart([&](const std::error_code& ec)
        {
            QMetaObject::invokeMethod(this, [this, ok=!ec]
            {
                setEndpointWorks(ok);
            });
        });

        _socks5Server.subscribeOnFailedStart([](asio::error_code)
        {
            // The failure is reported before the event loop runs, and exit() called that early is lost.
            QMetaObject::invokeMethod(qApp, []{ QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
        });
        _socks5Server.subscribeOnStop([&](const std::error_code& /*ec*/)
        {
            QMetaObject::invokeMethod(this, [this]
            {
                setEndpointWorks(false);
            });
        });

        _socks5Server.subscribeOnAccept([&](const std::shared_ptr<socks5::Session>& session, const std::error_code& ec)
        {
            _socks5Sessions.insert(session);
            QMetaObject::invokeMethod(this, [this, count=_socks5Sessions.size()]
            {
                setEndpointSessions(count);
            });
        });

        _socks5Server.subscribeOnConnect([&](const std::shared_ptr<socks5::Session>& session, const std::error_code& ec)
        {
            _socks5Sessions.insert(session);
            QMetaObject::invokeMethod(this, [this, count=_socks5Sessions.size()]
            {
                setEndpointSessions(count);
            });
        });

        _socks5Server.subscribeOnDisconnect([&](const std::shared_ptr<socks5::Session>& session, const std::error_code& ec)
        {
            _socks5Sessions.erase(session);
            QMetaObject::invokeMethod(this, [this, count=_socks5Sessions.size()]
            {
                setEndpointSessions(count);
            });
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Bridge::~Bridge()
    {
        QObject::disconnect();

        // Tasks posted by setup() refer to the server: let them run before it goes.
        std::promise<void> posted;
        auto postedDone = posted.get_future();
        utils::asio2Worker()->post([&posted]{ posted.set_value(); });
        postedDone.wait();

        _socks5Server.stop();

        while(!_socks5Sessions.empty())
        {
            std::shared_ptr<socks5::Session> session = *_socks5Sessions.begin();
            _socks5Sessions.erase(_socks5Sessions.begin());
            session->stop();
        }

        // аяяй как не хорошо
        while(!_socks5Server.is_stopped())
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::resumeHeld()
    {
        _socks5Server.resumeHeld();
    }

    void Bridge::setRvzClient(RvzClient* rvzClient)
    {
        _socks5Server.setRvzClient(rvzClient);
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
            if(!_gateId.isEmpty() && !_endpoint.isEmpty())
                _socks5Server.setup(_gateId.toStdString(), _endpoint.toStdString());
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::setEndpoint(QString v)
    {
        if(_endpoint != v)
        {
            _endpoint = v;
            endpointChanged();
            if(!_gateId.isEmpty() && !_endpoint.isEmpty())
                _socks5Server.setup(_gateId.toStdString(), _endpoint.toStdString());
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Bridge::setEnabled(bool v)
    {
        if(_enabled != v)
        {
            _enabled = v;
            enabledChanged();
            if(_enabled)
                _socks5Server.start();
            else
                _socks5Server.stop();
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
