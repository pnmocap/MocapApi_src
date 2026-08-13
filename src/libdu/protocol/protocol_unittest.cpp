#include "base/uv_wrapper.h"
#include "client.h"
#include "server.h"
#include <spdlog/spdlog.h>
#include <unittest/test_with_memory_check.hpp>
#pragma warning(disable:4996)

class UnittestServerObserver
    : public libdu::protocol::Server::Observer
    , public libdu::uv::Timer::Callable
{
public:

    explicit UnittestServerObserver()
        : _funConnectClientedCallback()
        , _funTimerCallback()
        , _funDisconnectClientedCallback()
        , _funMessageArrivedCallback()
    {}

    void connectClientedCallback(libdu::protocol::RemoteClient remoteClient)
    {
        _funConnectClientedCallback(remoteClient);
    }

    void disconnectClientedCallback(libdu::protocol::RemoteClient remoteClient)
    {
        _funDisconnectClientedCallback(remoteClient);
    }

    void messageArrivedCallback(const libdu::Buffer& buf, libdu::protocol::RemoteClient remoteClient)
    {
        _funMessageArrivedCallback(buf, remoteClient);
    }

    void setConnectClientedCallback(std::function<void(libdu::protocol::RemoteClient)> callback)
    {
        _funConnectClientedCallback = std::move(callback);
    }

    void setDisconnectClientedCallback(std::function<void(libdu::protocol::RemoteClient)> callback)
    {
        _funDisconnectClientedCallback = std::move(callback);
    }

    void setMessageArrivedCallback(std::function<void(const libdu::Buffer&, libdu::protocol::RemoteClient)> callback)
    {
        _funMessageArrivedCallback = std::move(callback);
    }

    void setTimerCallback(std::function<void(void)> callback)
    {
        _funTimerCallback = std::move(callback);
    }

    void timerCallback(libdu::uv::Timer&)
    {
        _funTimerCallback();
    }

    using ServerDelegate = libdu::protocol::Server::DelegateT<UnittestServerObserver>;

    ServerDelegate serverDelegate()
    {
        ServerDelegate serverDelegate(*this);
        serverDelegate._pfClientConnectedCallback = &UnittestServerObserver::connectClientedCallback;
        serverDelegate._pfClientDisconnectedCallback = &UnittestServerObserver::disconnectClientedCallback;
        serverDelegate._pfMessageArrivedCallback = &UnittestServerObserver::messageArrivedCallback;
        return std::move(serverDelegate);
    }

    std::function<void(libdu::protocol::RemoteClient)> _funConnectClientedCallback;

    std::function<void(void)> _funTimerCallback;

    std::function<void(libdu::protocol::RemoteClient)> _funDisconnectClientedCallback;

    std::function<void(const libdu::Buffer&, libdu::protocol::RemoteClient)> _funMessageArrivedCallback;

    UnittestServerObserver(const UnittestServerObserver& other) = delete;

    UnittestServerObserver& operator= (const UnittestServerObserver& other) = delete;

    UnittestServerObserver(UnittestServerObserver&& other) = delete;

    UnittestServerObserver& operator= (UnittestServerObserver&& other) = delete;
};

class UnittestClientObserver
    : public libdu::protocol::Client::Observer
    , public libdu::uv::Timer::Callable
{
public:

    explicit UnittestClientObserver()
        : _funConnectClientedCallback()
        , _funDisconnectClientedCallback()
        , _funTimerCallback()
        , _funMessageArrivedCallback()
    {}

    void setConnectClientedCallback(std::function<void(const std::string&, libdu::protocol::Client&)> callback_)
    {
        _funConnectClientedCallback = std::move(callback_);
    }

    void setDisconnectClientedCallback(std::function<void(libdu::protocol::Client&)> callback_)
    {
        _funDisconnectClientedCallback = std::move(callback_);
    }

    void setTimerCallback(std::function<void(void)> callback)
    {
        _funTimerCallback = std::move(callback);
    }

    void setMessageArrivedCallback(std::function<void(const libdu::Buffer&, libdu::protocol::Client&)> callback)
    {
        _funMessageArrivedCallback = std::move(callback);
    }

    void connectClientedCallback(const std::string& serverInfo,
        libdu::protocol::Client& client)
    {
        _funConnectClientedCallback(serverInfo, client);
    }

    void disconnectClientedCallback(libdu::protocol::Client& client)
    {
        _funDisconnectClientedCallback(client);
    }

    void timerCallback(libdu::uv::Timer& timer)
    {
        _funTimerCallback();
    }

    void messageArrivedCallback(const libdu::Buffer& buf,
        libdu::protocol::Client& client)
    {
        _funMessageArrivedCallback(buf, client);
    }

    using ClientDelegate = libdu::protocol::Client::DelegateT<UnittestClientObserver>;

    ClientDelegate clientDelegate()
    {
        return ClientDelegate(*this,
            &UnittestClientObserver::connectClientedCallback,
            &UnittestClientObserver::disconnectClientedCallback,
            &UnittestClientObserver::messageArrivedCallback);
    }

    std::function<void(void)> _testPco;

    UnittestClientObserver(const UnittestClientObserver& other) = delete;

    UnittestClientObserver& operator= (const UnittestClientObserver& other) = delete;

    UnittestClientObserver(UnittestClientObserver&& other) = delete;

    UnittestClientObserver& operator= (UnittestClientObserver&& other) = delete;

    std::function<void(const std::string&, libdu::protocol::Client&)> _funConnectClientedCallback;

    std::function<void(libdu::protocol::Client&)> _funDisconnectClientedCallback;

    std::function<void(void)> _funTimerCallback;

    std::function<void(const libdu::Buffer&, libdu::protocol::Client&)> _funMessageArrivedCallback;
};

TEST(protocol, client_connected)
{
    libdu::uv::Loop loop;
    loop.init();


    libdu::protocol::Client client_;
    libdu::protocol::Server server_;
    client_.setInfo("client");
    server_.setInfo("server");
    client_.init(loop);
    server_.init(loop);

    libdu::CLIENT_CONNECT_PARAMS client_connect_params = { 0 };

    client_connect_params.commandPort = 8080;
    client_connect_params.messagePort = 8081;
    ::strcpy(client_connect_params.serverAddress, "127.0.0.1");
    ::strcpy(client_connect_params.localAddress, "127.0.0.1");

    client_.open(client_connect_params);
    libdu::SERVER_CONNECT_PARAMS server_connect_params = { 0 };
    server_connect_params.commandPort = 8080;
    server_connect_params.messagePort = 8081;
    ::strcpy(server_connect_params.serverAddress, "127.0.0.1");

    UnittestServerObserver unittestServerCallable;
    unittestServerCallable.setConnectClientedCallback(
        [&](libdu::protocol::RemoteClient remoteClient) {
            server_.close();
            client_.close();

            std::cout << remoteClient.getEndpoint() << "-0x"
                << std::hex << std::setfill('0') << std::setw(16) << remoteClient.getConnectionId()
                << ";" << remoteClient.info()
                << std::endl;
        });
    server_.setDelegate(unittestServerCallable.serverDelegate());
    server_.open(server_connect_params);
    ASSERT_EQ(0, loop.run());
}

TEST(protocol, server_connected)
{
    libdu::uv::Loop loop;

    loop.init();

    libdu::protocol::Client client_;
    libdu::protocol::Server server_;
    client_.setInfo("client");
    server_.setInfo("server");
    client_.init(loop);
    server_.init(loop);

    libdu::CLIENT_CONNECT_PARAMS client_connect_params = { 0 };

    client_connect_params.commandPort = 8080;
    client_connect_params.messagePort = 8081;
    ::strcpy(client_connect_params.serverAddress, "127.0.0.1");
    ::strcpy(client_connect_params.localAddress, "127.0.0.1");

    client_.open(client_connect_params);

    UnittestClientObserver unittestClientObserver;
    unittestClientObserver.setConnectClientedCallback(
        [&](const std::string& serverInfo, libdu::protocol::Client&) {
            std::cout << "Connect server success : " << serverInfo << std::endl;
            server_.close();
            client_.close();
        });

    client_.setDelegate(unittestClientObserver.clientDelegate());
    libdu::SERVER_CONNECT_PARAMS server_connect_params = { 0 };
    server_connect_params.commandPort = 8080;
    server_connect_params.messagePort = 8081;
    ::strcpy(server_connect_params.serverAddress, "127.0.0.1");
    server_.open(server_connect_params);
    loop.run();
    ASSERT_EQ(0, loop.run());
}

TEST(protocol, server_send_message)
{
    libdu::uv::Timer timer;
    libdu::uv::Loop loop;

    loop.init();
    timer.init(loop);


    libdu::protocol::Client client_;
    libdu::protocol::Server server_;

    client_.init(loop);
    server_.init(loop);

    libdu::CLIENT_CONNECT_PARAMS client_connect_params = { 0 };

    client_connect_params.commandPort = 8080;
    client_connect_params.messagePort = 8081;
    ::strcpy(client_connect_params.serverAddress, "127.0.0.1");
    ::strcpy(client_connect_params.localAddress, "127.0.0.1");

    client_.open(client_connect_params);

    UnittestClientObserver unittestClientObserver;
    unittestClientObserver.setConnectClientedCallback(
        [&](const std::string& serverInfo, libdu::protocol::Client&) {
            std::cout << "Connect server success : " << serverInfo << std::endl;
            timer.start(unittestClientObserver,
                &UnittestClientObserver::timerCallback, 1000, 0);
        });
    unittestClientObserver.setTimerCallback([&] {
        const char data[] = "Hello Client";
        auto buf_ = server_.package(data, sizeof(data));
        server_.send(std::move(buf_));
        });
    unittestClientObserver.setMessageArrivedCallback(
        [&](const libdu::Buffer& buf, libdu::protocol::Client&) {
            ASSERT_GT(buf.size(), 0);
            client_.close();
            server_.close();
            timer.close();
        });

    client_.setDelegate(unittestClientObserver.clientDelegate());
    libdu::SERVER_CONNECT_PARAMS server_connect_params = { 0 };
    server_connect_params.commandPort = 8080;
    server_connect_params.messagePort = 8081;
    ::strcpy(server_connect_params.serverAddress, "127.0.0.1");
    server_.open(server_connect_params);
    ASSERT_EQ(0, loop.run());
}

TEST(protocol, client_send_message)
{
    libdu::uv::Timer timer;
    libdu::uv::Loop loop;

    loop.init();
    timer.init(loop);


    libdu::protocol::Client client_;
    libdu::protocol::Server server_;

    client_.init(loop);
    server_.init(loop);

    libdu::CLIENT_CONNECT_PARAMS client_connect_params = { 0 };

    client_connect_params.commandPort = 8080;
    client_connect_params.messagePort = 8081;
    ::strcpy(client_connect_params.serverAddress, "127.0.0.1");
    ::strcpy(client_connect_params.localAddress, "127.0.0.1");

    client_.open(client_connect_params);

    UnittestServerObserver unittestserverObserver;
    unittestserverObserver.setConnectClientedCallback(
        [&](libdu::protocol::RemoteClient remoteClient) {
            std::cout << remoteClient.getEndpoint() << "-"
                << std::hex << std::setfill('0') << std::setw(16) << remoteClient.getConnectionId()
                << ";" << remoteClient.info()
                << std::endl;

            timer.start(unittestserverObserver,
                &UnittestServerObserver::timerCallback, 1000, 0);
        });
    unittestserverObserver.setTimerCallback([&] {
        const char data[] = "Hello Client";
        auto buf_ = client_.package(data, sizeof(data));
        client_.send(std::move(buf_));
        });
    unittestserverObserver.setMessageArrivedCallback(
        [&](const libdu::Buffer& buf, libdu::protocol::RemoteClient remoteClient) {
            ASSERT_GT(buf.size(), 0);
            std::cout << "Received message from \"" << remoteClient.getEndpoint() << "-"
                << std::hex << std::setfill('0') << std::setw(16) << remoteClient.getConnectionId()
                << ";" << remoteClient.info() << "\"!"
                << std::endl;
            client_.close();
            server_.close();
            timer.close();
        });

    server_.setDelegate(unittestserverObserver.serverDelegate());
    libdu::SERVER_CONNECT_PARAMS server_connect_params = { 0 };
    server_connect_params.commandPort = 8080;
    server_connect_params.messagePort = 8081;
    ::strcpy(server_connect_params.serverAddress, "127.0.0.1");
    server_.open(server_connect_params);
    loop.run();
    ASSERT_EQ(0, loop.run());

}

TEST(protocol, multi_client)
{
    libdu::uv::Timer timer;
    libdu::uv::Loop loop;

    loop.init();
    timer.init(loop);

    const uint32_t kClientNumber = 10;

    std::vector<std::shared_ptr<libdu::protocol::Client>> clients;
    libdu::protocol::Server server_;

    libdu::CLIENT_CONNECT_PARAMS client_connect_params = { 0 };

    client_connect_params.commandPort = 8080;
    client_connect_params.messagePort = 8081;
    ::strcpy(client_connect_params.serverAddress, "127.0.0.1");
    ::strcpy(client_connect_params.localAddress, "127.0.0.1");

    clients.reserve(kClientNumber);
    for (uint32_t i = 0; i < kClientNumber; ++i) {
        auto client_ = std::make_shared<libdu::protocol::Client>();
        client_->init(loop);
        client_->setInfo(fmt::format("Client-{}", i));
        client_->open(client_connect_params);
        clients.push_back(client_);
    }

    server_.init(loop);

    UnittestClientObserver unittestClientObserver;
    unittestClientObserver.setConnectClientedCallback(
        [&](const std::string& serverInfo, libdu::protocol::Client&) {
            std::cout << "Connect server success : " << serverInfo << std::endl;
            timer.start(unittestClientObserver,
                &UnittestClientObserver::timerCallback, 1000, 0);
        });
    unittestClientObserver.setTimerCallback([&] {
        const char data[] = "Hello Client";
        auto buf_ = server_.package(data, sizeof(data));
        server_.send(std::move(buf_));
        });

    UnittestServerObserver unittestServerObserver;
    uint32_t numberOfRecvMessageClient = 0;
    unittestClientObserver.setMessageArrivedCallback(
        [&](const libdu::Buffer& buf, libdu::protocol::Client& client_) {
            ASSERT_GT(buf.size(), 0);
            std::cout << client_.getInfo() << " received message!" << std::endl;
            auto iter = std::find_if(clients.begin(), clients.end(),
                [&](std::shared_ptr<libdu::protocol::Client> client) {
                    return &client_ == client.get();
                });
            (*iter)->close();
            if (++numberOfRecvMessageClient == kClientNumber) {
                timer.start(unittestServerObserver, &UnittestServerObserver::timerCallback, 100, 0);
                unittestServerObserver.setTimerCallback([&] {
                    server_.close();
                    timer.close();
                    });
            }
        });

    for (auto client : clients) {
        client->setDelegate(unittestClientObserver.clientDelegate());
    }
    libdu::SERVER_CONNECT_PARAMS server_connect_params = { 0 };
    server_connect_params.commandPort = 8080;
    server_connect_params.messagePort = 8081;
    ::strcpy(server_connect_params.serverAddress, "127.0.0.1");
    server_.open(server_connect_params);

    unittestServerObserver.setConnectClientedCallback(
        [](libdu::protocol::RemoteClient remoteClient) {
            std::cout << "Connect into Client[" << remoteClient.getEndpoint() << "]-"
                << std::hex << std::setfill('0') << std::setw(16) << remoteClient.getConnectionId()
                << ";" << remoteClient.info()
                << std::endl;
        });
    unittestServerObserver.setDisconnectClientedCallback(
        [](libdu::protocol::RemoteClient remoteClient) {
            std::cout << "Disconnect out Client[" << remoteClient.getEndpoint() << "]-"
                << std::hex << std::setfill('0') << std::setw(16) << remoteClient.getConnectionId()
                << ";" << remoteClient.info()
                << std::endl;
        });
    server_.setDelegate(unittestServerObserver.serverDelegate());
    loop.run();
    ASSERT_EQ(0, loop.run());
}

TEST(protocol, server_close)
{
    libdu::uv::Timer timer;
    libdu::uv::Loop loop;

    loop.init();
    timer.init(loop);

    const uint32_t kClientNumber = 10;

    std::vector<std::shared_ptr<libdu::protocol::Client>> clients;
    libdu::protocol::Server server_;

    libdu::CLIENT_CONNECT_PARAMS client_connect_params = { 0 };

    client_connect_params.commandPort = 8080;
    client_connect_params.messagePort = 8081;
    ::strcpy(client_connect_params.serverAddress, "127.0.0.1");
    ::strcpy(client_connect_params.localAddress, "127.0.0.1");

    clients.reserve(kClientNumber);
    for (uint32_t i = 0; i < kClientNumber; ++i) {
        auto client_ = std::make_shared<libdu::protocol::Client>();
        client_->init(loop);
        client_->setInfo(fmt::format("Client-{}", i));
        client_->open(client_connect_params);
        clients.push_back(client_);
    }

    server_.init(loop);

    UnittestClientObserver unittestClientObserver;
    unittestClientObserver.setConnectClientedCallback(
        [&](const std::string& serverInfo, libdu::protocol::Client&) {
            std::cout << "Connect server success : " << serverInfo << std::endl;
            timer.start(unittestClientObserver,
                &UnittestClientObserver::timerCallback, 1000, 0);
        });
    unittestClientObserver.setTimerCallback([&] {
        const char data[] = "Hello Client";
        auto buf_ = server_.package(data, sizeof(data));
        server_.send(std::move(buf_));
        });

    UnittestServerObserver unittestServerObserver;
    uint32_t numberOfRecvMessageClient = 0;
    unittestClientObserver.setMessageArrivedCallback(
        [&](const libdu::Buffer& buf, libdu::protocol::Client& client_) {
            ASSERT_GT(buf.size(), 0);
            std::cout << client_.getInfo() << " received message!" << std::endl;

            if (++numberOfRecvMessageClient == kClientNumber) {
                timer.start(unittestServerObserver, &UnittestServerObserver::timerCallback, 1000, 0);
                unittestServerObserver.setTimerCallback([&] {
                    server_.close();

                    unittestClientObserver.setTimerCallback([&] {
                        for (auto client : clients) {
                            client->close();
                        }
                        timer.close();
                        });
                    timer.start(unittestClientObserver,
                        &UnittestClientObserver::timerCallback, 1000, 0);
                    });
            }
        });

    unittestClientObserver.setDisconnectClientedCallback([](libdu::protocol::Client& client_) {
        std::cout << client_.getInfo() << " is disconnect with server!" << std::endl;
        });

    for (auto client : clients) {
        client->setDelegate(unittestClientObserver.clientDelegate());
    }
    libdu::SERVER_CONNECT_PARAMS server_connect_params = { 0 };
    server_connect_params.commandPort = 8080;
    server_connect_params.messagePort = 8081;
    ::strcpy(server_connect_params.serverAddress, "127.0.0.1");
    server_.open(server_connect_params);

    unittestServerObserver.setConnectClientedCallback(
        [](libdu::protocol::RemoteClient remoteClient) {
            std::cout << "Connect into Client[" << remoteClient.getEndpoint() << "]-"
                << std::hex << std::setfill('0') << std::setw(16) << remoteClient.getConnectionId()
                << ";" << remoteClient.info()
                << std::endl;
        });
    unittestServerObserver.setDisconnectClientedCallback(
        [](libdu::protocol::RemoteClient remoteClient) {
            std::cout << "Disconnect out Client[" << remoteClient.getEndpoint() << "]-"
                << std::hex << std::setfill('0') << std::setw(16) << remoteClient.getConnectionId()
                << ";" << remoteClient.info()
                << std::endl;
        });
    server_.setDelegate(unittestServerObserver.serverDelegate());
    ASSERT_EQ(0, loop.run());
}
