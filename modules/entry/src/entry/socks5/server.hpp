#pragma once

#include <asio2/tcp/tcp_server.hpp>
#include "session.hpp"

namespace entry::socks5
{
    class Server
        : public asio2::tcp_server_impl_t<Server, Session>
    {
        using Base = asio2::tcp_server_impl_t<Server, Session>;

    public:
        Server();
        ~Server();

        void setRvzClient(RvzClient* rvzClient);
        void setup(std::string_view gateId, std::string_view endpoint);
        void start();
        void stop();

        void subscribeOnStart(std::function<void(asio::error_code)>);
        void subscribeOnStop(std::function<void(asio::error_code)>);
        void subscribeOnAccept(std::function<void(const std::shared_ptr<Session>& session, asio::error_code)>);
        void subscribeOnConnect(std::function<void(const std::shared_ptr<Session>& session, asio::error_code)>);
        void subscribeOnDisconnect(std::function<void(const std::shared_ptr<Session>& session, asio::error_code)>);

    private:
        RvzClient*      _rvzClient{};
        std::string     _host;
        std::string     _port;
        common::GateId  _gateId;
        bool            _started{};

        std::vector<std::function<void(asio::error_code)>>                                          _onStart;
        std::vector<std::function<void(asio::error_code)>>                                          _onStop;
        std::vector<std::function<void(const std::shared_ptr<Session>& session, asio::error_code)>> _onAccept;
        std::vector<std::function<void(const std::shared_ptr<Session>& session, asio::error_code)>> _onConnect;
        std::vector<std::function<void(const std::shared_ptr<Session>& session, asio::error_code)>> _onDisconnect;

    };
}
