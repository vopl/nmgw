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
            LOGI("tcp-to-socks5 server on start " << listen_address() << ":" << listen_port() << " " << ec);
        });

        bind_stop([&]
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 server on stop " << ec);
        });

        bind_accept([this](const std::shared_ptr<Session>& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 session " << session->remote_address() << ":" << session->remote_port() << " on accept " << ec);

            if(!ec)
                utils::setupTimeouts(session);
        });

        bind_connect([this](const std::shared_ptr<Session>& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 session " << session->remote_address() << ":" << session->remote_port() << " on connect " << session->remote_address() << ":" << session->remote_port() << " " << ec);
            assert(_rvzClient);
            session->setRvzClient(_rvzClient);
            session->setGateId(_gateId);
        });

        bind_disconnect([this](const std::shared_ptr<Session>& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 session " << session->remote_address() << ":" << session->remote_port() << " on disconnect " << session->remote_address() << ":" << session->remote_port() << " " << ec);
            session->processClose();
        });

        bind_recv([this](const std::shared_ptr<Session>& session, std::string_view data)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("tcp-to-socks5 session " << session->remote_address() << ":" << session->remote_port() << " on recv " << session->remote_address() << ":" << session->remote_port() << " " << data.size() << " bytes " << ec);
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
        _gateId = common::GateId{std::string{gateId}};

        static const std::regex rex(R"(^([\w.-]+(?:\.[\w\.-]+)+):([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$)");
        std::match_results<std::string_view::const_iterator> rexMatch;
        if(!std::regex_match(endpoint.begin(), endpoint.end(), rexMatch, rex))
        {
            LOGE("bad endpoint: " << std::quoted(endpoint));
            _host.clear();
            _port.clear();
            stop();
            return;
        }

        if(_host != rexMatch[1] || _port != rexMatch[2])
        {
            _host = rexMatch[1];
            _port = rexMatch[2];

            if(_started)
            {
                stop();
                start();
            }
        }

        sessions().for_each([&](const SessionPtr& session)
        {
            session->setGateId(_gateId);
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::start()
    {
        _started = true;
        Base::start(_host, _port);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::stop()
    {
        _started = false;
        Base::post([&]
        {
            Base::stop();
        });
    }
}
