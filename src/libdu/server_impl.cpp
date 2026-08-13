#include "server_impl.h"
#include <cassert>

namespace libdu {

    Server::AsyncObserver::Impl::Impl() 
        : _clientConnectedCallback()
        , _clientDisconnectedCallback()
        , _clientLostCallback()
        , _errorOccurredCallback()
        , _messageArrivedCallback()
    {}

    Server::AsyncObserver::Impl::Impl(const Impl & other) 
        : _clientConnectedCallback(other._clientConnectedCallback)
        , _clientDisconnectedCallback(other._clientDisconnectedCallback)
        , _clientLostCallback(other._clientLostCallback)
        , _errorOccurredCallback(other._errorOccurredCallback)
        , _messageArrivedCallback(other._messageArrivedCallback)
    {}

    namespace internal {

        ServerObserver::ServerObserver() 
            : Server::AsyncObserver()
            , _mutex()
        {}

        ServerObserver& ServerObserver::operator= (Server::AsyncObserver && other) 
        {
            std::lock_guard<std::mutex> lock(_mutex);
            *static_cast<Server::AsyncObserver*>(this) = other;
            return *this;
        }

        void ServerObserver::notifyClientConnected(std::shared_ptr<ClientRef::Impl> client) 
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_clientConnectedCallback) {
                    impl()->_clientConnectedCallback(ClientRef(client));
                }
            }
        }

        void ServerObserver::notifyClientDisconnected(std::shared_ptr<ClientRef::Impl> client) 
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_clientDisconnectedCallback) {
                    impl()->_clientDisconnectedCallback(ClientRef(client));
                }
            }
        }

        void ServerObserver::notifyClientLost(std::shared_ptr<ClientRef::Impl> client) 
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_clientLostCallback) {
                    impl()->_clientLostCallback(ClientRef(client));
                }
            }
        }

        void ServerObserver::notifyErrorOccurred(std::error_code error_)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_errorOccurredCallback) {
                    impl()->_errorOccurredCallback(std::move(error_));
                }
            }
        }

        void ServerObserver::notifyMessageArrived(const Buffer & buf,
            std::shared_ptr<ClientRef::Impl> client)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_messageArrivedCallback) {
                    impl()->_messageArrivedCallback(buf, ClientRef(client));
                }
            }
        }
    }

    Server::Impl::Impl() 
        : _observer()
        , _futureForServerInit()
        , _loop()
        , _server()
        , _asyncTaskQueue()
        , _thread()
        , _isOpened(false)
        , _serverConnectParams{0}
        , _mutexClientMap()
        , _clientMap()
        , _info()
    {}

    Server::Impl::~Impl()
    {
        if (_thread.joinable()) {
            _thread.join();
        }
    }

    void Server::Impl::open(const SERVER_CONNECT_PARAMS & connect_params) 
    {
        assert(!_isOpened);
        assert(connect_params.messagePort != connect_params.commandPort);
        _isOpened = true;
        auto promiseForServerInit = std::make_shared<std::promise<void>>(std::promise<void>());
        _futureForServerInit = std::make_unique<std::future<void>>(promiseForServerInit->get_future());
        ::memcpy(&_serverConnectParams, &connect_params, sizeof(_serverConnectParams));
        _thread = std::thread([this, promiseForServerInit] {
            _loop = std::make_unique<uv::Loop>();
            _server = std::make_unique<protocol::Server>();
            _asyncTaskQueue = std::make_unique<base::AsyncTaskQueue>();

            using Delegate = protocol::Server::DelegateT<Server::Impl>;
            Delegate delegate_(*this);
            delegate_._pfClientConnectedCallback = &Impl::clientConnectedCallback;
            delegate_._pfClientDisconnectedCallback = &Impl::clientDisconnectedCallback;
            delegate_._pfMessageArrivedCallback = &Impl::messageArrivedCallback;
            _server->setDelegate(delegate_);
            _loop->init();
            _server->init(*_loop);
            _server->setInfo(_info);
            _server->open(_serverConnectParams);
            _asyncTaskQueue->open(*_loop);
            promiseForServerInit->set_value();

            _loop->run();
            _loop->close();
            _asyncTaskQueue = nullptr;
            _server = nullptr;
            _loop = nullptr;

            _isOpened = false;
        });
    }

    void Server::Impl::checkAndWaitInitFinish() 
    {
        if (nullptr != _futureForServerInit) {
            _futureForServerInit->wait();
            _futureForServerInit = nullptr;
        }
    }

    void Server::Impl::sendInternal(Buffer buffer) 
    {
        auto bufs = protocol::create_unversal_data_packets([this] {
            return _server->generateFrameNumber();
        }, buffer.impl()->data(), buffer.impl()->size());
        std::vector<Buffer> bufToSend;
        bufToSend.reserve(bufs.size());
        for (auto & buf : bufs){
            static_cast<uint8_t&>(buf[0]) |= protocol::eServerFlag;
            bufToSend.emplace_back(buf);
        }
        _server->send(std::move(bufToSend));
    }

    void Server::Impl::send(Buffer buffer) 
    {
        assert(buffer);
        assert(nullptr != _asyncTaskQueue);

        _asyncTaskQueue->queue(
            [buffer, this] {

            sendInternal(std::move(buffer));
        });
    }

    void Server::Impl::send(Buffer buffer, protocol::RemoteClient endpoint_)
    {
        assert(buffer);
        assert(nullptr != _asyncTaskQueue);

        _asyncTaskQueue->queue(
            [buffer, endpoint_, this] {
            _server->send(buffer, endpoint_);
        });
    }

    void Server::Impl::clientConnectedCallback(protocol::RemoteClient remoteClient)
    {
        notifyClientCallback(
            [this] (std::shared_ptr<ClientRef::Impl> client_){
            _observer.notifyClientConnected(client_);
        }, std::move(remoteClient));
    }

    std::vector<ClientRef> Server::Impl::clients(void) 
    {
        std::vector<ClientRef> clients_;
        std::unique_lock<std::mutex> lock(_mutexClientMap);
        clients_.reserve(_clientMap.size());
        for (auto & cp : _clientMap) {
            clients_.emplace_back(cp.second);
        }
        return std::move(clients_);
    }

    void Server::Impl::setInfo(std::string info_) 
    {
        _info = info_;
        if (nullptr != _asyncTaskQueue) {
            _asyncTaskQueue->queue(
                [this, info_] {
                _server->setInfo(info_);
            });
        }
    }

    void Server::Impl::close() 
    {
        assert(nullptr != _asyncTaskQueue);

        _asyncTaskQueue->queue([this] {
            _asyncTaskQueue->close();
            _server->close();
        });
    }

    void Server::Impl::clientDisconnectedCallback(protocol::RemoteClient remoteClient) 
    {
        notifyClientCallback(
            [this](std::shared_ptr<ClientRef::Impl> client_){
            _observer.notifyClientDisconnected(client_);
        }, remoteClient);
    }

    void Server::Impl::messageArrivedCallback(const Buffer & buf, protocol::RemoteClient remoteClient) 
    {
        notifyClientCallback(
            [this](const Buffer & buf, std::shared_ptr<ClientRef::Impl> client_) {
            _observer.notifyClientDisconnected(client_);
        }, remoteClient, buf);
    }
}