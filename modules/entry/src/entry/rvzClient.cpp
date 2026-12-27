#include "rvzClient.hpp"
#include <utils.hpp>
#include <logger.hpp>

namespace std
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    template <class T>
    std::ostream& operator<<(std::ostream& out, const std::vector<T>& vec)
    {
        out << '[';
        bool afterFirst = false;
        for(const T& e : vec)
        {
            if(afterFirst)
                out << ',';
            else
                afterFirst = true;

            out << e;
        }
        out << ']';
        return out;
    }
}

namespace entry
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    RvzClient::RvzClient()
        : _rpcsClient{utils::initBufferSize, utils::maxBufferSize, *utils::asio2Worker()}
    {
        utils::setupTimeouts(_rpcsClient);

        _rpcsClient.set_verify_mode(asio::ssl::verify_peer | asio::ssl::verify_fail_if_no_peer_cert);
        _rpcsClient.set_cert_buffer(
                    utils::readAllFile("../etc/ca.crt", ":/etc/ca.crt"),
                    utils::readAllFile("../etc/client.crt", ":/etc/client.crt"),
                    utils::readAllFile("../etc/client.key", ":/etc/client.key"),
                    utils::readAllFile("../etc/client.pswd", ":/etc/client.pswd"));
        asio::error_code ec = asio2::get_last_error();
        LOGI("set cert " << ec);

        _rpcsClient.set_dh_buffer(utils::readAllFile("../etc/dh2048.pem", ":/etc/dh2048.pem"));
        ec = asio2::get_last_error();
        LOGI("set dh params " << ec);

        _rpcsClient.bind_connect([this]
        {
            asio::error_code ec = asio2::get_last_error();
            if(ec && ec != asio::error::operation_aborted)
                LOGE("rvz-client failed to connect to " << _rendezvousHost << ":" << _rendezvousPort << " " << ec);
            else
                LOGI("rvz-client on connect " << ec);
            for(const auto& cb: _onConnect)
                cb(ec);

            // A cancelled attempt never reached the link: neither an error to log nor a failed link to count.
            if(ec == asio::error::operation_aborted)
                return;

            if(ec)
            {
                _backoff.noteFailedAttempt();
                // A client that has never connected gets no disconnect, so the delay is set here as well.
                _rpcsClient.set_auto_reconnect(true, _backoff.delay());
                logBackoff();
                return;
            }
            _backoff.noteConnected();

            // A reply is a small write following an unacknowledged one: Nagle holds it until the peer's delayed ack.
            _rpcsClient.set_no_delay(true);

            if(_entryId)
            {
                _rpcsClient.async_call([entryId = _entryId]
                {
                    asio::error_code ec = asio2::get_last_error();
                    LOGI("rvz-client call entry-intro " << entryId << " " << ec);
                }, "entry-intro", _entryId);
            }

            _rpcsClient.start_timer("ping", utils::pingInterval, [this]
            {
                if(!_rpcsClient.is_started())
                    return;

                _rpcsClient.async_call([this]
                {
                    asio::error_code ec = asio2::get_last_error();
                    LOGI("rvz-client call ping" << " " << ec);

                    if(ec != asio2::rpc::make_error_code(asio2::rpc::error::timed_out))
                        return;

                    LOGE("rvz-client lost connection to " << _rendezvousHost << ":" << _rendezvousPort << ", reconnecting");

                    dropLink();
                }, utils::pingTimeout, "ping");
            });
        });

        _rpcsClient.bind_disconnect([this]
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("rvz-client on disconnect " << ec);

            _backoff.noteDisconnected();
            // asio2 reads the delay only once this handler is over.
            _rpcsClient.set_auto_reconnect(true, _backoff.delay());
            logBackoff();

            for(const auto& cb: _onDisconnect)
                cb(ec);

            {
                std::set<common::Socks5Id> orphans;
                for(const auto& [socksId, _] : _onSocks5Input)
                    orphans.emplace(socksId);
                for(const auto& [socksId, _] : _onSocks5Closed)
                    orphans.emplace(socksId);

                for(const common::Socks5Id& socks5Id : orphans)
                    activateOnSocks5Closed(socks5Id);
            }

            _onSocks5Input.clear();
            _onSocks5Closed.clear();
        });

        _rpcsClient.bind("pong", []
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("rvz-client on pong " << " " << ec);
        });

        _rpcsClient.bind("gate-list", [this](std::vector<common::GateId> gateIds)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("rvz-client on gate-list " << gateIds << " " << ec);
            for(const auto& cb: _onGateList)
                cb(gateIds);
        });

        _rpcsClient.bind("socks5-close", [this](common::Socks5Id socks5Id)
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("rvz-client on socks5-close " << socks5Id << " " << ec);
            activateOnSocks5Closed(socks5Id);
        });

        _rpcsClient.bind("socks5-traf", [&](common::Socks5Id socks5Id, std::string data)
        {
            asio::error_code ec = asio2::get_last_error();
            if(ec)
                LOGI("rvz-client on socks5-traf " << socks5Id << " " << data.size() << " bytes " << ec);

            if(ec)
                return;

            activateOnSocks5Input(socks5Id, std::move(data));
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    RvzClient::~RvzClient()
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::actualizeRendezvous(std::string host, std::string port)
    {
        if (_rendezvousHost != host || _rendezvousPort != port)
        {
            _rendezvousHost = std::move(host);
            _rendezvousPort = std::move(port);
            if (_started)
            {
                _rpcsClient.post([&]
                {
                    resetBackoff();
                    dropLink();
                    _rpcsClient.stop();
                    if(!_rendezvousHost.empty() && !_rendezvousPort.empty())
                        _rpcsClient.async_start(_rendezvousHost, _rendezvousPort);
                });
            }
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::actualizeEntry(common::EntryId entryId)
    {
        if(_entryId != entryId)
        {
            _entryId = std::move(entryId);
            if(_rpcsClient.is_started())
            {
                _rpcsClient.async_call([entryId = _entryId]
                {
                    asio::error_code ec = asio2::get_last_error();
                    LOGI("rvz-client call entry-intro " << entryId << " " << ec);
                }, "entry-intro", _entryId);
            }
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::start()
    {
        if(!_started)
        {
            _started = true;
            // asio2 reads the reconnect options on its io thread, so they are set there as well.
            _rpcsClient.post([this]
            {
                resetBackoff();
            });
            if(!_rendezvousHost.empty() && !_rendezvousPort.empty())
                _rpcsClient.async_start(_rendezvousHost, _rendezvousPort);
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::stop()
    {
        _started = false;
        _rpcsClient.post([&]
        {
            dropLink();
            _rpcsClient.stop();
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::dropLink()
    {
        // An explicit stop() waits for the peer's TLS close_notify, which a dead peer never sends, and
        // cancels the auto reconnect. A closed socket fails the pending read at once instead: stop()
        // after it is done without waiting, and without a stop() asio2 reconnects by itself.
        asio::error_code ec;
        _rpcsClient.socket().lowest_layer().close(ec);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::logBackoff()
    {
        std::chrono::seconds delay = std::chrono::duration_cast<std::chrono::seconds>(_backoff.delay());
        if(delay > std::chrono::seconds{1})
            LOGI("rvz-client next reconnect in " << delay.count() << " s after " << _backoff.failedLinks() << " short-lived links");
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::resetBackoff()
    {
        _backoff.reset();
        _rpcsClient.set_auto_reconnect(true, _backoff.delay());
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::subscribeOnConnect(std::function<void(asio::error_code)> cb)
    {
        _onConnect.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::subscribeOnDisconnect(std::function<void(asio::error_code)> cb)
    {
        _onDisconnect.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::subscribeOnGateList(std::function<void(std::vector<common::GateId>)> cb)
    {
        _onGateList.emplace_back(std::move(cb));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::socks5Open(const common::GateId& gateId, std::function<void(common::Socks5Id)> completition)
    {
        _rpcsClient.async_call([this, completition, gateId](common::Socks5Id socks5Id)
        {
            asio::error_code ec = asio2::get_last_error();
            if(!ec && socks5Id == common::Socks5Id{})
            {
                LOGW("rvz-client call entry-socks5-open " << gateId << " - no such gate, the client request is held until it shows up");
            }
            else
            {
                LOGI("rvz-client call entry-socks5-open " << gateId << " -> " << socks5Id << " " << ec);
            }

            if(ec)
            {
                if(socks5Id != common::Socks5Id{})
                {
                    activateOnSocks5Closed(socks5Id);
                    socks5Close(socks5Id);
                }
            }

            completition(socks5Id);
        }, "entry-socks5-open", gateId);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    bool RvzClient::subscribeOnSocks5(common::Socks5Id socks5Id, std::function<void(std::string)> onInput, std::function<void()> onClosed)
    {
        bool inserted = _onSocks5Input.emplace(socks5Id, std::move(onInput)).second;
        if(!inserted)
        {
            // The rendezvous has given this id to a second session, and nothing tells the two apart:
            // the tunnel is closed and both clients reconnect. The elder session is closed here, and
            // its own close makes the rendezvous close the tunnel.
            LOGE("rvz-client socks5 " << socks5Id << " opened by a second session, the tunnel is closed");

            activateOnSocks5Closed(socks5Id);
            return false;
        }

        _onSocks5Closed.emplace(socks5Id, std::move(onClosed));
        return true;
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::socks5Output(common::Socks5Id socks5Id, std::string data, std::function<void()> confirmed)
    {
        std::size_t dataSize = data.size();
        _rpcsClient.async_call([this, socks5Id, dataSize, confirmed = std::move(confirmed)]() mutable
        {
            asio::error_code ec = asio2::get_last_error();
            if(ec)
                LOGI("rvz-client call entry-socks5-traf " << socks5Id << " " << dataSize << " bytes " << ec);

            if(ec)
            {
                activateOnSocks5Closed(socks5Id);
                socks5Close(socks5Id);
            }

            if(confirmed)
                confirmed();
        }, "entry-socks5-traf", socks5Id, std::move(data));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::socks5Close(common::Socks5Id socks5Id)
    {
        _onSocks5Input.erase(socks5Id);
        _onSocks5Closed.erase(socks5Id);
        _rpcsClient.async_call([socks5Id]()
        {
            asio::error_code ec = asio2::get_last_error();
            LOGI("rvz-client call entry-socks5-close " << socks5Id << " " << ec);
        }, "entry-socks5-close", socks5Id);
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::activateOnSocks5Input(common::Socks5Id socks5Id, std::string data)
    {
        auto iter = _onSocks5Input.find(socks5Id);
        if(_onSocks5Input.end() == iter)
            socks5Close(socks5Id);
        else
            iter->second(std::move(data));
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void RvzClient::activateOnSocks5Closed(common::Socks5Id socks5Id)
    {
        _onSocks5Input.erase(socks5Id);

        auto iter = _onSocks5Closed.find(socks5Id);
        if(_onSocks5Closed.end() != iter)
        {
            auto cb = std::move(iter->second);
            _onSocks5Closed.erase(iter);
            cb();
        }
    }
}
