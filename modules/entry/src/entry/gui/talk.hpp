#pragma once
#include <QObject>
#include "bridgesModel.hpp"

namespace entry::gui
{
    class Talk
        : public QObject
    {
        Q_OBJECT
        Q_PROPERTY(QString entryId                READ getEntryId                WRITE setEntryId                NOTIFY entryIdChanged                FINAL)
        Q_PROPERTY(QString gateId                 READ getGateId                 WRITE setGateId                 NOTIFY  gateIdChanged                FINAL)
        Q_PROPERTY(QString rendezvousHost         READ getRendezvousHost         WRITE setRendezvousHost         NOTIFY rendezvousHostChanged         FINAL)
        Q_PROPERTY(QString rendezvousPort         READ getRendezvousPort         WRITE setRendezvousPort         NOTIFY rendezvousPortChanged         FINAL)
        Q_PROPERTY(QString rendezvousConnectivity READ getRendezvousConnectivity WRITE setRendezvousConnectivity NOTIFY rendezvousConnectivityChanged FINAL)

        Q_PROPERTY(QStringList gateIds            READ getGateIds                WRITE setGateIds                NOTIFY gateIdsChanged                FINAL)

        Q_PROPERTY(BridgesModel* bridgesModel     READ getBridgesModel                                           NOTIFY bridgesModelChanged           FINAL);

    public:
        Talk();
        ~Talk();

        void setRvzClient(RvzClient* rvzClient);

    public:
        Q_INVOKABLE void storeBridges();
        Q_INVOKABLE void deleteBridge(int index);
        Q_INVOKABLE void closing();

    public:
        QString getEntryId() const;
        void setEntryId(const QString& value);

        QString getGateId() const;
        void setGateId(const QString& value);

        QString getRendezvousHost() const;
        void setRendezvousHost(const QString& value);

        QString getRendezvousPort() const;
        void setRendezvousPort(const QString& value);

        QString getRendezvousConnectivity() const;
        void setRendezvousConnectivity(const QString& value);

        QStringList getGateIds() const;
        void setGateIds(const QStringList& value);

        BridgesModel* getBridgesModel() const;
        void resizeBridges(int count);
        QList<Bridge*> getBridges() const;
        Bridge* addNewBridge();

    signals:
        void applyStateRequested();
        void storeBridgesRequested();
        void entryIdChanged();
        void gateIdChanged();
        void rendezvousHostChanged();
        void rendezvousPortChanged();
        void rendezvousConnectivityChanged();
        void gateIdsChanged();
        void bridgesModelChanged();

    private:
        QString     _entryId;
        QString     _gateId;
        QString     _rendezvousHost;
        QString     _rendezvousPort;
        QString     _rendezvousConnectivity;
        QStringList _gateIds;

        BridgesModel* _bridgesModel;
    };
}
