#pragma once

#include <asio2/tcp/tcp_session.hpp>
#include <common.hpp>

namespace entry
{
    class RvzClient;
}

namespace entry::socks5
{
    class Session
        : public asio2::tcp_session_t<Session>
    {
        using Base = asio2::tcp_session_t<Session>;

    public:
        Session(asio2::detail::session_mgr_t<Session>&  sessionMgr,
                asio2::detail::listener_t&              listener,
                const std::shared_ptr<asio2::io_t>&     rwio,
                std::size_t                             init_buf_size,
                std::size_t                             max_buf_size);
        ~Session();

        void setRvzClient(RvzClient* rvzClient);
        void setGateId(const common::GateId& gateId);
        void processOutput(std::string_view data = {});
        void processClose();
        void armGreetingDeadline();
        // The gate was absent when this client asked for a tunnel: try again.
        void resumeHeld();

    private:
        void downstreamLogickTick();
        bool downstreamWorks() const;
        void sendDownstream(std::string data);

    private:
        enum class DownstreamState
        {
            null,
            opening,
            work,
            fail,
        };

    private:
        RvzClient*              _rvzClient{};
        common::GateId          _gateId;
        DownstreamState         _downStreamState{};
        common::Socks5Id        _downstreamId{};
        static constexpr int    _greetingTimerId = 288451;
        std::deque<std::string> _output;

        // Bytes queued in _output while there is no tunnel; a client that keeps sending without
        // waiting for a reply is closed instead of being queued without limit.
        static constexpr std::size_t _maxHeldOutput = 256 * 1024;
        std::size_t                  _heldOutput{};

        // Bytes handed to the rendezvous by calls it has not answered yet. While they are over
        // _maxUnconfirmedOutput, the client socket is left unread, so that a slow link to the
        // rendezvous does not pile the client's data up in the memory; the reading goes on once
        // they are back at half of it. The limit is also a ceiling on the upload rate, about one
        // window per round trip to the rendezvous, so it is kept above a bandwidth-delay product
        // of a home link.
        static constexpr std::size_t _maxUnconfirmedOutput = 1024 * 1024;
        std::size_t                  _unconfirmedOutput{};
        bool                         _readingPaused{};

        // Set when the session has asked asio2 to stop: the stop completes asynchronously, and what
        // the client still sends until then must neither be held nor answered.
        bool                         _closing{};

        // The greeting timer runs until the client's first bytes. stop_timer costs a post to the io
        // thread even when the timer is gone, so the flag keeps it to one call per session.
        bool                         _greetingTimerArmed{};
    };

    using SessionPtr = std::shared_ptr<Session>;
}
