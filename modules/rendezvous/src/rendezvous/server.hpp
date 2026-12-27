#pragma once

#include <asio2/rpc/rpcs_server.hpp>
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/composite_key.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <boost/multi_index/sequenced_index.hpp>
#include <common.hpp>
#include <functional>

namespace rendezvous
{
    namespace bmi = boost::multi_index;

    class Server
    {
        using SessionPtr = std::shared_ptr<asio2::rpcs_session>;
    public:
        Server();
        ~Server();

        void start();
        void stop();

        // Called when the port could not be taken or a certificate file is missing or empty:
        // the process is up, but rendezvous is not.
        void subscribeOnFailedStart(std::function<void(asio::error_code)> cb);

    private:
        void distributeGateList(const SessionPtr& target = {});

    private:
        asio2::rpcs_server _rpcsServer;
        std::vector<std::function<void(asio::error_code)>> _onFailedStart;

    private:
        struct Client
        {
            SessionPtr      _session;
            common::EntryId _entryId;
            common::GateId  _gateId;
        };

        using ClientBySession = bmi::member<Client, SessionPtr , &Client::_session>;
        using ClientByEntryId = bmi::member<Client, common::EntryId, &Client::_entryId>;
        using ClientByGateId  = bmi::member<Client, common::GateId, &Client::_gateId>;

        using Clients = bmi::multi_index_container<
            Client,
            bmi::indexed_by<
                bmi::ordered_unique    <bmi::tag<ClientBySession>, ClientBySession>,
                bmi::ordered_non_unique<bmi::tag<ClientByEntryId>, ClientByEntryId>,
                bmi::ordered_non_unique<bmi::tag<ClientByGateId >, ClientByGateId >
            >
        >;

        Clients _clients;

        // A client that reconnects presents its id on a new session, while the session it left stays until
        // it times out and keeps answering lookups by id. Returns the sessions that were closed.
        std::vector<SessionPtr> closeReplacedSessions(const std::function<bool(const Client&)>& hasSameId, const SessionPtr& session);

    private:
        struct Socks5
        {
            SessionPtr          _entrySession;
            SessionPtr          _gateSession;
            common::Socks5Id    _id{};
        };

        using Socks5ByEntrySession = bmi::member<Socks5, SessionPtr,        &Socks5::_entrySession>;
        using Socks5ByGateSession  = bmi::member<Socks5, SessionPtr,        &Socks5::_gateSession>;
        using Socks5ById           = bmi::member<Socks5, common::Socks5Id,  &Socks5::_id>;

        using Socks5s = bmi::multi_index_container<
            Socks5,
            bmi::indexed_by<
                bmi::ordered_non_unique<bmi::tag<Socks5ByEntrySession>, Socks5ByEntrySession>,
                bmi::ordered_non_unique<bmi::tag<Socks5ByGateSession >, Socks5ByGateSession >,
                bmi::ordered_unique    <bmi::tag<Socks5ById          >, Socks5ById          >
            >
        >;

        Socks5s             _socks5s;
        common::Socks5Id    _socks5IdGen{};
    };
}
