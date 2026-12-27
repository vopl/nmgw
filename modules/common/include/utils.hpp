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
#ifdef QT_CORE_LIB
            if(!qtPath.empty())
            {
                // The embedded copy is the one the component was built with, which is not the one
                // the deployment provides: a certificate mismatch shows up only as a failed handshake.
                LOGW("unable to open for reading: " << path << " [" << std::error_code{errno, std::generic_category()}.message()
                     << "], using the copy built into the executable: " << qtPath);
                return qtReadAllFile(QString::fromStdString(qtPath)).toStdString();
            }
#endif
            LOGE("unable to open for reading: " << path);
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
    // minutes later.
    inline static constexpr std::chrono::milliseconds pingInterval = std::chrono::seconds{5};
    inline static constexpr std::chrono::milliseconds pingTimeout  = std::chrono::seconds{10};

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
