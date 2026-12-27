#pragma once
#include <QObject>
#include <set>
#include "../socks5/server.hpp"
#include "../socks5/session.hpp"

namespace entry::gui
{
    class Bridge
        : public QObject
    {
        Q_OBJECT
        Q_PROPERTY(QString  gateId              READ getGateId              WRITE setGateId     NOTIFY  gateIdChanged           FINAL)
        Q_PROPERTY(QString  endpoint            READ getEndpoint            WRITE setEndpoint   NOTIFY  endpointChanged         FINAL)

        Q_PROPERTY(bool     enabled             READ getEnabled             WRITE setEnabled    NOTIFY  enabledChanged          FINAL)
        Q_PROPERTY(bool     gateWorks           READ getGateWorks                               NOTIFY  gateWorksChanged        FINAL)
        Q_PROPERTY(bool     endpointWorks       READ getEndpointWorks                           NOTIFY  endpointWorksChanged    FINAL)
        Q_PROPERTY(int      endpointSessions    READ getEndpointSessions                        NOTIFY  endpointSessionsChanged FINAL)

    public:
        Bridge();
        ~Bridge();

        void setRvzClient(RvzClient* rvzClient);
        void resumeHeld();

    public:
        QString  getGateId() const;
        QString  getEndpoint() const;
        bool     getEnabled() const;
        bool     getGateWorks() const;
        bool     getEndpointWorks() const;
        int      getEndpointSessions() const;

    public:
        void setGateId(QString);
        void setEndpoint(QString);
        void setEnabled(bool);
        void setGateWorks(bool);
        void setEndpointWorks(bool);
        void setEndpointSessions(int);

    signals:
        void gateIdChanged();
        void endpointChanged();
        void enabledChanged();
        void gateWorksChanged();
        void endpointWorksChanged();
        void endpointSessionsChanged();

    private:
        QString  _gateId{};
        QString  _endpoint{};
        bool     _enabled{};
        bool     _gateWorks{};
        bool     _endpointWorks{};
        int      _endpointSessions{};

    private:
        socks5::Server _socks5Server;

        std::set<std::shared_ptr<socks5::Session>> _socks5Sessions;
    };
}
