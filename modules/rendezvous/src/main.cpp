
#include "rendezvous/server.hpp"
#include "utils.hpp"
#include <logger.hpp>
#include <filesystem>
#include <atomic>
#include <memory>

namespace rvz = rendezvous;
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

    rvz::Server rvzServer;

    // A signal ends the process with success, a port that could not be taken ends it with a failure.
    struct Finish
    {
        std::promise<int> _promise;
        std::atomic<bool> _done{};
    };
    auto finish = std::make_shared<Finish>();
    auto finishWith = [finish](int exitCode)
    {
        if(!finish->_done.exchange(true))
            finish->_promise.set_value(exitCode);
    };
    rvzServer.subscribeOnFailedStart([finishWith](asio::error_code)
    {
        finishWith(EXIT_FAILURE);
    });

    rvzServer.start();

    /////////0/////////1/////////2/////////3/////////4/////////5/////////6/////////7
    asio::signal_set signalset(utils::asio2Worker()->get_context());
    signalset.add(SIGINT);
    signalset.add(SIGTERM);
    signalset.async_wait([finishWith](const asio::error_code& ec, int signo) mutable
    {
        if (ec)
            return;
#ifdef _WIN32
        LOGI("signal " << signo << " " << ec);
#else
        LOGI("signal " << strsignal(signo) << " " << ec);
#endif
        finishWith(EXIT_SUCCESS);
    });

    int exitCode = finish->_promise.get_future().get();
    rvzServer.stop();

    // An outstanding wait keeps the io context running, and the pool's stop waits for it to finish.
    asio::error_code ec;
    signalset.cancel(ec);

    utils::asio2Worker()->stop();
    LOGI("done");
    return exitCode;
}
