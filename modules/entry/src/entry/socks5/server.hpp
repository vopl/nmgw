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

    private:
        RvzClient*      _rvzClient{};
        std::string     _host;
        std::string     _port;
        common::GateId  _gateId;
        bool            _started{};
    };
}
