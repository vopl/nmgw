#include "server.hpp"
#include <utils.hpp>
#include <logger.hpp>

namespace gate::socks5
{
    namespace
    {
        constexpr const char*    listenAddress = "127.9.9.19";
        constexpr unsigned short listenPort = 17052;
        constexpr int            handshakeTimerId = 288452;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Server::Server()
        : _implServer{utils::initBufferSize, utils::maxBufferSize, *utils::asio2Worker()}
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Server::~Server()
    {
        stop();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::start()
    {
        _implServer.bind_accept([](const ImplSessionPtr& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("socks5 server on accept " << ec);

            if(!ec)
            {
                utils::setupTimeouts(session);
                session->set_no_delay(true);

                asio2::socks5::options opts;
                opts.set_methods(asio2::socks5::method::anonymous);
                session->set_socks5_options(std::move(opts));

                // The timers set above are armed by the first receive, which the socks5 handshake
                // precedes: a client that never sends its greeting would stay for good.
                session->start_timer(handshakeTimerId, utils::handshakeTimeout, 1, [session = session.get()]
                {
                    if(!session->is_stopped())
                        session->stop();
                });
            }
        });

        _implServer.bind_connect([](const ImplSessionPtr& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("socks5 server on connect " << ec);
        });

        _implServer.bind_disconnect([](const ImplSessionPtr& /*session*/)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("socks5 server on disconnect " << ec);

        });

        _implServer.bind_socks5_handshake([](const ImplSessionPtr& session)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("socks5 server on handshake " << ec);

            session->stop_timer(handshakeTimerId);
        });

        _implServer.bind_start([this]()
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("socks5 server on start " << ec);

            if(ec)
            {
                // Without the port the gate only looks alive: an entry reaching this id gets a tunnel
                // served by whoever holds the port, or by nobody.
                LOGE("socks5 server failed to start on " << listenAddress << ":" << listenPort << " " << ec);
                for(const auto& cb: _onFailedStart)
                    cb(ec);
            }
        });

        _implServer.bind_stop([]()
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("socks5 server on stop " << ec);
        });

        _implServer.start(listenAddress, listenPort);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnFailedStart(std::function<void(asio::error_code)> cb)
    {
        _onFailedStart.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::stop()
    {
        _implServer.post([this]
        {
            auto implClients = std::move(_implClients);
            for(auto& [socks5Id, client] : implClients)
            {
                client->stop();
            }

            if(_implServer.is_started())
                _implServer.stop();
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::open(common::Socks5Id socks5Id)
    {
        if(_implClients.find(socks5Id) != _implClients.end())
        {
            // The rendezvous has given this id to a second tunnel, and the old client would mix the data
            // of the two: the tunnel is closed, and the entry closes both client sessions.
            LOGE("socks5 client " << socks5Id << " opened twice, the tunnel is closed");
            close(socks5Id);
            return;
        }

        auto [iter, inserted] = _implClients.emplace(
                                    socks5Id,
                                    std::make_shared<ImplClient>(utils::initBufferSize, utils::maxBufferSize, *utils::asio2Worker()));
        ImplClientPtr client = iter->second;
        utils::setupTimeouts(client);

        // A tunnel is one connection to our own socks5 server. A reconnect would pair the new
        // client socket with an accepted session that never gets a handshake, and nothing closes it.
        client->set_auto_reconnect(false);

        auto onClose = [socks5Id, this]
        {
            if(_implClients.erase(socks5Id))
            {
                for(const auto& onClosed: _onClosed)
                    onClosed(socks5Id);
            }
        };

        // Handlers must not own the client: a shared_ptr cycle keeps the object alive after disconnect.
        client->bind_connect([socks5Id, onClose, client = client.get()]
        {
            asio::error_code ec = asio2::get_last_error();
            if(ec == asio::error::operation_aborted)
            {
                // The tunnel was closed while this client was still connecting.
                LOGI("socks5 client " << socks5Id << " on connect " << ec);
            }
            else if(ec)
            {
                // Never happens in a healthy gate, which is what makes it worth an error level.
                LOGE("socks5 client " << socks5Id << " on connect " << ec);
            }

            if(ec)
                onClose();
            else
                client->set_no_delay(true);
        });

        client->bind_recv([socks5Id, this](std::string_view data)
        {
            asio::error_code ec = asio2::get_last_error();
            if(ec)
                LOGI("socks5 client " << socks5Id << " on recv " << data.size() << " bytes " << ec);

            if(ec)
                return;

            for(const auto& onInput: _onInput)
                onInput(socks5Id, std::string{data});
        });

        client->bind_disconnect([socks5Id, onClose]()
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("socks5 client " << socks5Id << " on disconnect " << ec);
            onClose();
        });

        client->async_start("127.9.9.19", 17052);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    bool Server::output(common::Socks5Id socks5Id, std::string data)
    {
        auto iter = _implClients.find(socks5Id);
        if(_implClients.end() == iter)
            return false;

        std::size_t dataSize = data.size();
        iter->second->async_send(std::move(data), [socks5Id, dataSize]
        {
            asio::error_code ec = asio2::get_last_error();
            if(ec)
                LOGI("socks5 client " << socks5Id << " sent " << dataSize << " bytes " << ec);
        });
        return true;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::close(common::Socks5Id socks5Id)
    {
        auto iter = _implClients.find(socks5Id);
        if(_implClients.end() == iter)
            return;

        ImplClientPtr implClient = iter->second;
        _implClients.erase(iter);

        // Must also run while the client is still connecting: otherwise nothing owns it once
        // the connect completes, and the pair with our socks5 server stays open forever.
        implClient->stop();

        for(const auto& onClosed: _onClosed)
            onClosed(socks5Id);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::closeAll()
    {
        while(!_implClients.empty())
            close(_implClients.begin()->first);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnInput(std::function<void(common::Socks5Id, std::string)> cb)
    {
        _onInput.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Server::subscribeOnClosed(std::function<void(common::Socks5Id)> cb)
    {
        _onClosed.emplace_back(std::move(cb));
    }
}
