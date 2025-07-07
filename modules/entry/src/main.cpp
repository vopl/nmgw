#include <logger.hpp>
#include <filesystem>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSettings>
#include <QRandomGenerator>
#include "entry/rvzClient.hpp"
#include "entry/socks5/server.hpp"
#include "entry/gui/talk.hpp"
#include "utils.hpp"
#include <cstring>

namespace fs = std::filesystem;

int main(int argc, char* argv[])
{
    //set current path near executable
    {
        std::error_code ec;
        fs::path executablePath = fs::canonical(argv[0], ec);
        if(ec)
        {
            LOGE("unable to determine current directory " << ec);
            return EXIT_FAILURE;
        }

        fs::path executableDir = executablePath.parent_path();
        fs::current_path(executableDir, ec);
        if(ec)
        {
            LOGE("unable to set current directory to " << executableDir << " " << ec);
            return EXIT_FAILURE;
        }
    }

    utils::asio2Worker()->start();

    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("vopl");
    QCoreApplication::setOrganizationDomain("vopl");
    QCoreApplication::setApplicationName("nmgw-entry");

    entry::gui::Talk guiTalk;

    QSettings settings;

    if(settings.value("entryId").isNull())
    {
        QRandomGenerator gen{QRandomGenerator::securelySeeded()};
        std::string value;
        for(std::size_t i{}; i<32; ++i)
            value += (char)gen.bounded('a', 'z');
        settings.setValue("entryId", QString::fromLocal8Bit(value));
    }
    if(settings.value("rendezvousHost").isNull())
        settings.setValue("rendezvousHost", RENDEZVOUS_HOST);
    if(settings.value("rendezvousPort").isNull())
        settings.setValue("rendezvousPort", RENDEZVOUS_PORT);

    guiTalk.setEntryId(settings.value("entryId").toString());
    guiTalk.setGateId(settings.value("gateId").toString());
    guiTalk.setRendezvousHost(settings.value("rendezvousHost").toString());
    guiTalk.setRendezvousPort(settings.value("rendezvousPort").toString());

    entry::RvzClient rvzClient;
    entry::socks5::Server socks5Server;
    socks5Server.setRvzClient(&rvzClient);

    auto actualizeRvzClient = [&]
    {
        utils::asio2Worker()->post([&,
                                   host=settings.value("rendezvousHost").toString().toStdString(),
                                   port=settings.value("rendezvousPort").toString().toStdString(),
                                   entryId=settings.value("entryId").toString().toStdString(),
                                   gateId=settings.value("gateId").toString().toStdString()]
        {
            rvzClient.actualizeEntry(common::EntryId{entryId});
            rvzClient.actualizeRendezvous(std::move(host), std::move(port));
            socks5Server.setup(gateId, "127.0.0.1:1080");
        });
    };
    actualizeRvzClient();

    QObject::connect(&guiTalk, &entry::gui::Talk::applyStateRequested, [&]
    {
        settings.setValue("entryId", guiTalk.getEntryId());
        settings.setValue("gateId", guiTalk.getGateId());
        settings.setValue("rendezvousHost", guiTalk.getRendezvousHost());
        settings.setValue("rendezvousPort", guiTalk.getRendezvousPort());
        actualizeRvzClient();
    });

    auto storeBridges = [&]
    {
        settings.remove("bridges");
        settings.beginWriteArray("bridges");
        QList<entry::gui::Bridge*> bridges = guiTalk.getBridges();
        for (qsizetype i = 0; i < bridges.size(); ++i)
        {
            settings.setArrayIndex(i);

            entry::gui::Bridge* bridge = bridges[i];
            settings.setValue("gateId", bridge->getGateId());
            settings.setValue("endpoint", bridge->getEndpoint());
            settings.setValue("enabled", bridge->getEnabled());
        }
        settings.endArray();
    };

    auto setupBridges = [&]
    {
        QList<entry::gui::Bridge*> bridges = guiTalk.getBridges();

        QSet<QString> endpointsUsed;
        bool someChanged{};

        for (qsizetype i = 0; i < bridges.size(); ++i)
        {
            entry::gui::Bridge* bridge = bridges[i];
            if(bridge->getGateId().isEmpty())
            {
                bridge->setEnabled(false);
                continue;
            }

            QString endpoint = bridge->getEndpoint();
            if(endpoint.isEmpty() || endpointsUsed.contains(endpoint))
            {
                for(;;)
                {
                    int endpointGen = settings.value("endpointGen", QVariant(2)).toInt();
                    settings.setValue("endpointGen", QVariant(endpointGen+1));

                    int d0 = 127;
                    int d1 = (endpointGen / 0xffff) % 0xff;
                    int d2 = (endpointGen / 0xff  ) % 0xff;
                    int d3 = (endpointGen         ) % 0xff;

                    if(0 == d3 || 0xff == d3)
                        continue;

                    endpoint = QString{"%1.%2.%3.%4:1080"}.arg(d0).arg(d1).arg(d2).arg(d3);

                    if(!endpointsUsed.contains(endpoint))
                        break;
                }

                bridge->setEnabled(false);
                bridge->setEndpoint(endpoint);
                someChanged = true;
            }
            endpointsUsed.insert(endpoint);
        }

        if(someChanged)
            storeBridges();
    };

    auto loadBridges = [&]
    {
        guiTalk.resizeBridges(settings.beginReadArray("bridges"));
        QList<entry::gui::Bridge*> bridges = guiTalk.getBridges();
        for (qsizetype i = 0; i < bridges.size(); ++i)
        {
            settings.setArrayIndex(i);

            entry::gui::Bridge* bridge = bridges[i];
            bridge->setGateId(settings.value("gateId").toString());
            bridge->setEndpoint(settings.value("endpoint").toString());
            bridge->setEnabled(settings.value("enabled").toBool());
        }
        settings.endArray();

        setupBridges();
    };

    QMetaObject::invokeMethod(&guiTalk, loadBridges);
    QObject::connect(&guiTalk, &entry::gui::Talk::storeBridgesRequested, storeBridges);

    rvzClient.subscribeOnConnect([&](asio::error_code ec)
    {
        if (ec)
        {
            socks5Server.stop();
            QMetaObject::invokeMethod(&guiTalk, [&, txt=QString::fromLocal8Bit(ec.message())]{guiTalk.setRendezvousConnectivity(txt);});
            return;
        }

        socks5Server.start();
        QMetaObject::invokeMethod(&guiTalk, [&]{guiTalk.setRendezvousConnectivity("ok");});
    });

    rvzClient.subscribeOnDisconnect([&](asio::error_code /*ec*/)
    {
        socks5Server.stop();
        QMetaObject::invokeMethod(&guiTalk, [&]{guiTalk.setRendezvousConnectivity("none");});
    });

    rvzClient.subscribeOnGateList([&](std::vector<common::GateId> gateIds_)
    {
        QMetaObject::invokeMethod(&guiTalk, [gateIds_, &guiTalk, &setupBridges]
        {
            QList<entry::gui::Bridge*> bridges = guiTalk.getBridges();

            QSet<QString> gateIds;
            for(const common::GateId& gateId_ : gateIds_)
            {
                QString gateId = QString::fromStdString(gateId_._value);
                gateIds.insert(gateId);

                bool exists = false;
                for (qsizetype i = 0; i < bridges.size(); ++i)
                {
                    entry::gui::Bridge* bridge = bridges[i];
                    if(gateId == bridge->getGateId())
                    {
                        exists = true;
                        break;
                    }
                }

                if(!exists)
                    guiTalk.addNewBridge()->setGateId(gateId);
            }

            for (qsizetype i = 0; i < bridges.size(); ++i)
            {
                entry::gui::Bridge* bridge = bridges[i];
                bridge->setGateWorks(gateIds.contains(bridge->getGateId()));
            }

            setupBridges();

            guiTalk.setGateIds(gateIds.values());
        });
    });

    rvzClient.start();

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    asio::signal_set signalset(utils::asio2Worker()->get_context());
    signalset.add(SIGINT);
    signalset.add(SIGTERM);
    signalset.async_wait([&](const asio::error_code& ec, int signo)
    {
        if (ec)
            return;
#ifdef _WIN32
        LOGI("signal " << signo << " " << ec);
#else
        LOGI("signal " << strsignal(signo) << " " << ec);
#endif
        app.quit();
    });

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("cppTalk", &guiTalk);
    engine.load("qrc:/src/entry/gui.qml");

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    int exitCode = app.exec();

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    rvzClient.stop();
    socks5Server.stop();
    asio::error_code ec;
    signalset.cancel(ec);

    utils::asio2Worker()->stop();
    LOGI("done");
    return exitCode;
}
