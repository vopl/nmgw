#include "session.hpp"
#include "../rvzClient.hpp"
#include <logger.hpp>
#include <utils.hpp>
#include <cassert>

namespace entry::socks5
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Session::Session(asio2::detail::session_mgr_t<Session>& sessionMgr,
                     asio2::detail::listener_t&             listener,
                     const std::shared_ptr<asio2::io_t>&    rwio,
                     std::size_t                            init_buf_size,
                     std::size_t                            max_buf_size)
        : Base{sessionMgr, listener, rwio, init_buf_size, max_buf_size}
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    Session::~Session()
    {
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Session::setRvzClient(RvzClient* rvzClient)
    {
        assert(!_rvzClient);
        _rvzClient = rvzClient;
        downstreamLogickTick();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Session::setGateId(const common::GateId& gateId)
    {
        if (_gateId != gateId)
        {
            if(_downstreamId != common::Socks5Id{})
            {
                _rvzClient->socks5Close(_downstreamId);
                _downstreamId = {};
            }
            _downStreamState = {};
            _output = {};
            _heldOutput = {};

            _gateId = gateId;
            downstreamLogickTick();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Session::processOutput(std::string_view data)
    {
        if(_closing)
            return;

        // The tunnel is opened on connect, so this is called with no data before the client speaks:
        // the greeting deadline counts until the client's first bytes.
        if(!data.empty() && _greetingTimerArmed)
        {
            _greetingTimerArmed = false;
            stop_timer(_greetingTimerId);
        }

        if(!downstreamWorks())
        {
            if(!data.empty())
            {
                if(_heldOutput + data.size() > _maxHeldOutput)
                {
                    LOGW("tcp-to-socks5 session " << remote_address() << ":" << remote_port()
                         << " closed: " << _heldOutput + data.size() << " bytes held without a tunnel");
                    _closing = true;
                    stop();
                    return;
                }

                _heldOutput += data.size();
                _output.emplace_back(data);
            }
            return;
        }

        while(!_output.empty())
        {
            _heldOutput -= _output.front().size();
            sendDownstream(std::move(_output.front()));
            _output.pop_front();
        }

        if(!data.empty())
            sendDownstream(std::string{data});
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Session::sendDownstream(std::string data)
    {
        std::size_t dataSize = data.size();
        _unconfirmedOutput += dataSize;
        if(_unconfirmedOutput > _maxUnconfirmedOutput && !_readingPaused)
        {
            _readingPaused = true;
            pause_recv();
            LOGI("tcp-to-socks5 session " << remote_address() << ":" << remote_port()
                 << " reading paused: " << _unconfirmedOutput << " bytes not confirmed by the rendezvous");
        }

        // The rendezvous answers a call once the data is on its way to the gate, so the answers are
        // what bounds the memory: whatever the client sends beyond the limit waits in its socket.
        _rvzClient->socks5Output(_downstreamId, std::move(data), [this, holder = shared_from_this(), dataSize]
        {
            _unconfirmedOutput -= dataSize;

            if(!_readingPaused || _unconfirmedOutput > _maxUnconfirmedOutput / 2)
                return;

            _readingPaused = false;
            if(is_started())
            {
                resume_recv();
                LOGI("tcp-to-socks5 session " << remote_address() << ":" << remote_port()
                     << " reading resumed: " << _unconfirmedOutput << " bytes not confirmed");
            }
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Session::processClose()
    {
        // The greeting timer and a pending open may complete after the client is gone.
        stop_timer(_greetingTimerId);
        if(_downstreamId != common::Socks5Id{})
        {
            _rvzClient->socks5Close(_downstreamId);
            _downstreamId = {};
        }
        _downStreamState = {};
        _output = {};
        _heldOutput = {};
        _readingPaused = false;
        // A paused read holds the session until it is dropped.
        resume_recv();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Session::armGreetingDeadline()
    {
        // Until the client's first bytes: a client that never sends its greeting holds a tunnel of its own.
        _greetingTimerArmed = true;
        start_timer(_greetingTimerId, utils::handshakeTimeout, 1, [this]
        {
            if(!is_started())
                return;

            LOGI("tcp-to-socks5 session " << remote_address() << ":" << remote_port()
                 << " closed: no greeting within " << std::chrono::duration_cast<std::chrono::seconds>(utils::handshakeTimeout).count() << " s");
            stop();
        });
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Session::resumeHeld()
    {
        if(DownstreamState::fail != _downStreamState || !is_started())
            return;

        _downStreamState = DownstreamState::null;
        downstreamLogickTick();
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    void Session::downstreamLogickTick()
    {
        if(!is_started())
            return;

        if(!_rvzClient || !_gateId)
        {
            _downStreamState = {};
            _downstreamId = {};
            return;
        }

        switch(_downStreamState)
        {
        case DownstreamState::null:
            _rvzClient->socks5Open(_gateId, [this, holder = shared_from_this()](common::Socks5Id downstreamId)
            {
                _downstreamId = downstreamId;
                if(!is_started())
                {
                    // The client left while the open was pending: a tunnel must not outlive its client.
                    if(downstreamId)
                        _rvzClient->socks5Close(downstreamId);
                    _downstreamId = {};
                    _downStreamState = {};
                    return;
                }
                if(downstreamId)
                {
                    _downStreamState = DownstreamState::work;

                    if(!_rvzClient->subscribeOnSocks5(_downstreamId,
                        [this, holder = shared_from_this()](std::string data)
                        {
                            if(!is_started())
                                return;

                            std::size_t dataSize = data.size();
                            async_send(std::move(data), [this, dataSize]
                            {
                                asio::error_code ec = asio2::get_last_error();
                                if(ec)
                                    LOGI("tcp-to-socks5 session " << remote_address() << ":" << remote_port() << " sent " << dataSize << " bytes " << ec);
                            });
                        },
                        [this, holder = shared_from_this()]
                        {
                            if(!is_started())
                                return;

                            stop();
                        }))
                    {
                        // The tunnel is closing since its id went to one more session.
                        _closing = true;
                        stop();
                        return;
                    }

                    processOutput();
                }
                else
                {
                    // No gate with this id. The request stays held until the gate list changes, so the
                    // rendezvous is not asked again, and the client leaves by its own timeout meanwhile.
                    _downStreamState = DownstreamState::fail;
                }
            });
            _downStreamState = DownstreamState::opening;
            break;
        case DownstreamState::opening:
        case DownstreamState::work:
        case DownstreamState::fail:
            break;
        default:
            //std::unreachable();
            std::abort();
        }
    }

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    bool Session::downstreamWorks() const
    {
        return DownstreamState::work == _downStreamState && _downstreamId != common::Socks5Id{};
    }
}
