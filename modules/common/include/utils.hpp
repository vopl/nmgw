#pragma once

#ifdef QT_CORE_LIB
#   include <QString>
#   include <QByteArray>
#   include <QFile>
#endif

#include <cerrno>
#include <fstream>
#include <system_error>
#include <logger.hpp>
#include <asio2/base/iopool.hpp>

namespace utils
{
    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
#ifdef QT_CORE_LIB
    inline QByteArray qtReadAllFile(QString path)
    {
        QFile file{path};
        if(!file.open(QFile::ReadOnly))
        {
            LOGE("unable to open for reading: " << path.toStdString() << " [" << file.errorString().toStdString() << "]");
            return {};
        }
        return file.readAll();
    }
#endif

    inline std::string readAllFile(const std::string& path, const std::string& qtPath)
    {
        std::ifstream ifs{path.c_str(), std::ios::in | std::ios::binary | std::ios::ate};
        if(!ifs)
        {
            const std::string reason = std::error_code{errno, std::generic_category()}.message();
#ifdef QT_CORE_LIB
            if(!qtPath.empty())
            {
                // The embedded copy is the one the component was built with, which is not the one
                // the deployment provides: a certificate mismatch shows up only as a failed handshake.
                LOGW("unable to open for reading: " << path << " [" << reason
                     << "], using the copy built into the executable: " << qtPath);
                return qtReadAllFile(QString::fromStdString(qtPath)).toStdString();
            }
#endif
            LOGE("unable to open for reading: " << path << " [" << reason << "]");
            return {};
        }

        std::ifstream::pos_type fileSize = ifs.tellg();
        ifs.seekg(0, std::ios::beg);

        std::string res;
        res.resize(fileSize);
        ifs.read(res.data(), fileSize);

        return res;
    }

    std::shared_ptr<asio2::iopool> asio2Worker();

    inline static constexpr std::size_t initBufferSize  = 32768;
    inline static constexpr std::size_t maxBufferSize   = (std::numeric_limits<std::size_t>::max)();

    inline static constexpr std::chrono::milliseconds transactionTimeout    = std::chrono::minutes{2};
    inline static constexpr std::chrono::milliseconds silenceTimeout        = std::chrono::hours{1};

    // The connection to the rendezvous can be lost without the socket reporting it, e.g. when a NAT entry
    // expires while the laptop sleeps: an unanswered ping is the only sign, tcp retransmission gives up
    // minutes later. Even a live path can stall for seconds, up to 13 were seen: a timeout that short
    // would drop every tunnel of the client, so the timeout keeps a margin above that.
    inline static constexpr std::chrono::milliseconds pingInterval = std::chrono::seconds{5};
    inline static constexpr std::chrono::milliseconds pingTimeout  = std::chrono::seconds{20};

    // A client that has not sent its socks5 greeting by then is closed: the asio2 timers are armed by
    // the first receive, which the greeting precedes.
    inline static constexpr std::chrono::milliseconds handshakeTimeout = std::chrono::seconds{30};

    // Reconnect pacing. Two clients with one id replace each other on every connect, and a fixed 1 s
    // delay turns that into a storm of TLS handshakes. A link that did not last makes the next attempt
    // later, a stable one returns the delay to the initial value.
    class ReconnectBackoff
    {
    public:
        std::chrono::steady_clock::duration delay() const
        {
            if(_failedLinks >= 5)
                return std::chrono::seconds{30};

            return std::chrono::seconds{1} * (1u << _failedLinks);
        }

        unsigned int failedLinks() const
        {
            return _failedLinks;
        }

        void noteConnected()
        {
            _connectedAt = Clock::now();
        }

        void noteFailedAttempt()
        {
            _connectedAt = {};
            ++_failedLinks;
        }

        void noteDisconnected()
        {
            // An attempt that never connected is counted by noteFailedAttempt already.
            if(_connectedAt == TimePoint{})
                return;

            Clock::duration lived = Clock::now() - _connectedAt;
            _connectedAt = {};
            if(lived >= stableSession)
                _failedLinks = 0;
            else
                ++_failedLinks;
        }

        void reset()
        {
            _connectedAt = {};
            _failedLinks = 0;
        }

    private:
        using Clock = std::chrono::steady_clock;
        using TimePoint = Clock::time_point;

        static constexpr Clock::duration stableSession = std::chrono::seconds{30};

        TimePoint     _connectedAt{};
        unsigned int  _failedLinks{};
    };

    template <class Channel>
    void setupTimeouts(Channel& channel)
    {
        if constexpr(requires {channel->set_keep_alive(true)                   ;}) channel->set_keep_alive(true);
        if constexpr(requires {channel->set_silence_timeout(silenceTimeout)    ;}) channel->set_silence_timeout(silenceTimeout);
        if constexpr(requires {channel->set_default_timeout(transactionTimeout);}) channel->set_default_timeout(transactionTimeout);
        if constexpr(requires {channel->set_timeout(transactionTimeout)        ;}) channel->set_timeout(transactionTimeout);

        if constexpr(requires {channel.set_keep_alive(true)                   ;}) channel.set_keep_alive(true);
        if constexpr(requires {channel.set_silence_timeout(silenceTimeout)    ;}) channel.set_silence_timeout(silenceTimeout);
        if constexpr(requires {channel.set_default_timeout(transactionTimeout);}) channel.set_default_timeout(transactionTimeout);
        if constexpr(requires {channel.set_timeout(transactionTimeout)        ;}) channel.set_timeout(transactionTimeout);
    }
}
