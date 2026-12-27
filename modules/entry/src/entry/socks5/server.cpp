#include "server.hpp"
#include "../rvzClient.hpp"
#include <utils.hpp>
#include <logger.hpp>

namespace entry::socks5
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Server::Server()
        : Base{utils::initBufferSize, utils::maxBufferSize, *utils::asio2Worker()}
    {
        bind_start([&]
        {
            asio::error_code ec = asio2::get_last_error();
            for(const auto& cb: _onStart)
                cb(ec);

            if(ec)
                LOGE("tcp-to-socks5 server failed to start on " << _host << ":" << _port << " " << ec);
            else
                LOGI("tcp-to-socks5 server on start " << listen_address() << ":" << listen_port());

            if(ec && _firstStart)
            {
                for(const auto& cb: _onFailedStart)
                    cb(ec);
            }
            _firstStart = false;

        });

        bind_stop([&]
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 server on stop " << ec);
            for(const auto& cb: _onStop)
                cb(ec);
        });

        bind_accept([this](const std::shared_ptr<Session>& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 session " << session->remote_address() << ":" << session->remote_port() << " on accept " << ec);
            for(const auto& cb: _onAccept)
                cb(session, ec);

            if(!ec)
            {
                utils::setupTimeouts(session);
                session->set_no_delay(true);
                session->armGreetingDeadline();
            }
        });

        bind_connect([this](const std::shared_ptr<Session>& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 session " << session->remote_address() << ":" << session->remote_port() << " on connect " << session->remote_address() << ":" << session->remote_port() << " " << ec);
            for(const auto& cb: _onConnect)
                cb(session, ec);
            assert(_rvzClient);
            session->setRvzClient(_rvzClient);
            session->setGateId(_gateId);
        });

        bind_disconnect([this](const std::shared_ptr<Session>& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 session " << session->remote_address() << ":" << session->remote_port() << " on disconnect " << session->remote_address() << ":" << session->remote_port() << " " << ec);
            for(const auto& cb: _onDisconnect)
                cb(session, ec);
            session->processClose();
        });

        bind_recv([this](const std::shared_ptr<Session>& session, std::string_view data)
        {
            asio::error_code ec = asio2::get_last_error();
            if(ec)
                LOGI("tcp-to-socks5 session " << session->remote_address() << ":" << session->remote_port() << " on recv " << session->remote_address() << ":" << session->remote_port() << " " << data.size() << " bytes " << ec);

            if(ec)
                return;

            session->processOutput(data);
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Server::~Server()
    {
        stop();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::setRvzClient(RvzClient* rvzClient)
    {
        assert(!_rvzClient);
        _rvzClient = rvzClient;
        sessions().for_each([&](const SessionPtr& session)
        {
            session->setRvzClient(_rvzClient);
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::setup(std::string_view gateId, std::string_view endpoint)
    {
        if(endpoint != _endpoint)
        {
            _endpoint = endpoint;

            static const std::regex rex(R"(^([\w.-]+(?:\.[\w\.-]+)+):([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$)");
            std::match_results<std::string_view::const_iterator> rexMatch;
            if(!std::regex_match(endpoint.begin(), endpoint.end(), rexMatch, rex))
            {
                LOGE("bad endpoint: " << std::quoted(endpoint));

                // The bridge stays enabled, so that a fixed endpoint starts it again.
                _host.clear();
                _port.clear();
                Base::stop();
            }
            else if(_host != rexMatch[1] || _port != rexMatch[2])
            {
                _host = rexMatch[1];
                _port = rexMatch[2];

                if(_started)
                {
                    stop();
                    start();
                }
            }
        }

        // Sessions belong to the io thread, and so does the gate id they read.
        utils::asio2Worker()->post([this, gateId = common::GateId{std::string{gateId}}]
        {
            _gateId = gateId;
            sessions().for_each([&](const SessionPtr& session)
            {
                session->setGateId(_gateId);
            });
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::start()
    {
        _started = true;
        // setup() leaves no address for a bad endpoint: the bridge then serves nothing until it is fixed.
        if(_host.empty() || _port.empty())
            return;

        Base::start(_host, _port);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnFailedStart(std::function<void(asio::error_code)> cb)
    {
        _onFailedStart.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::resumeHeld()
    {
        sessions().for_each([](const SessionPtr& session)
        {
            session->post([session]
            {
                session->resumeHeld();
            });
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::stop()
    {
        _started = false;
        Base::stop();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnStart(std::function<void(asio::error_code)> cb)
    {
        _onStart.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnStop(std::function<void(asio::error_code)> cb)
    {
        _onStop.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnAccept(std::function<void(const std::shared_ptr<Session>& session, asio::error_code)> cb)
    {
        _onAccept.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnConnect(std::function<void(const std::shared_ptr<Session>& session, asio::error_code)> cb)
    {
        _onConnect.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnDisconnect(std::function<void(const std::shared_ptr<Session>& session, asio::error_code)> cb)
    {
        _onDisconnect.emplace_back(std::move(cb));
    }
}
