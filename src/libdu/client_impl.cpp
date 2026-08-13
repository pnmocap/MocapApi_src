#include "client_impl.h"
#include <cassert>

namespace libdu {
    Client::AsyncObserver::Impl::Impl() 
        : _connectedServerCallback()
        , _serverLostCallback()
        , _serverDisconnectedCallback()
        , _errorOccurredCallback()
        , _messageArriveCallback()
    {}

    Client::AsyncObserver::Impl::Impl(const Impl & other) 
        : _connectedServerCallback(other._connectedServerCallback)
        , _serverLostCallback(other._serverLostCallback)
        , _serverDisconnectedCallback(other._serverDisconnectedCallback)
        , _errorOccurredCallback(other._errorOccurredCallback)
        , _messageArriveCallback(other._messageArriveCallback)
    {}

    namespace internal {

        ClientObserver::ClientObserver()
            : Client::AsyncObserver()
            , _mutex()
        {}

        ClientObserver& ClientObserver::operator= (Client::AsyncObserver && other)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            *static_cast<Client::AsyncObserver*>(this) = other;
            return *this;
        }

        void ClientObserver::notifyConnectedServer(const std::string & serverInfo)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_connectedServerCallback) {
                    impl()->_connectedServerCallback(serverInfo);
                }
            }
        }

        void ClientObserver::notifyServerLost(void)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_serverLostCallback) {
                    impl()->_serverLostCallback();
                }
            }
        }

        void ClientObserver::notifyServerDisconnected(void)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_serverDisconnectedCallback) {
                    impl()->_serverDisconnectedCallback();
                }
            }
        }

        void ClientObserver::notifyErrorOccurred(std::error_code error)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_errorOccurredCallback) {
                    impl()->_errorOccurredCallback(error);
                }
            }
        }

        void ClientObserver::notifyMessageArrive(const Buffer & buffer)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (nullptr != impl()) {
                if (impl()->_messageArriveCallback) {
                    impl()->_messageArriveCallback(buffer);
                }
            }
        }
    }

    Client::Impl::Impl()
        : _observer()
        , _futureForServerInit()
        , _isOpened(false)
        , _loop()
        , _client()
        , _asyncTaskQueue()
        , _thread()
        , _clientConnectParams{0}
        , _info()
    {
    }

    Client::Impl::~Impl() 
    {
        if (_thread.joinable()) {
            _thread.join();
        }
    }

    void Client::Impl::open(const CLIENT_CONNECT_PARAMS & connect_params) 
    {
        assert(!_isOpened);
        assert(connect_params.messagePort != connect_params.commandPort);

        _isOpened = true;
        auto promiseForServerInit = std::make_shared<std::promise<void>>(std::promise<void>());
        _futureForServerInit = std::make_unique<std::future<void>>(promiseForServerInit->get_future());
        ::memcpy(&_clientConnectParams, &connect_params, sizeof(_clientConnectParams));
        _thread = std::thread([this, promiseForServerInit] {
            _loop = std::make_unique<uv::Loop>();
            _client = std::make_unique<protocol::Client>();
            _asyncTaskQueue = std::make_unique<base::AsyncTaskQueue>();

            using Delegate = protocol::Client::DelegateT<Client::Impl>;
            Delegate delegate_(*this, 
                &Impl::connectCallback, 
                &Impl::disconnectCallback, 
                &Impl::messageArrivedCallback);
            _client->setDelegate(delegate_);
            _loop->init();
            _client->init(*_loop);
            _client->setInfo(_info);
            _client->open(_clientConnectParams);
            _asyncTaskQueue->open(*_loop);
            promiseForServerInit->set_value();

            _loop->run();
            _loop->close();
            _asyncTaskQueue = nullptr;
            _client = nullptr;
            _loop = nullptr;

            _isOpened = false;
        });
    }

    void Client::Impl::checkAndWaitInitFinish() 
    {
        if (nullptr != _futureForServerInit) {
            _futureForServerInit->wait();
            _futureForServerInit = nullptr;
        }
    }

    void Client::Impl::close() 
    {
        assert(nullptr != _asyncTaskQueue);

        _asyncTaskQueue->queue(
            [this] {
            _asyncTaskQueue->close();
            _client->close();
        });
    }

    void Client::Impl::setInfo(std::string info_) 
    {
        _info = info_;
        if (nullptr != _asyncTaskQueue) {
            _asyncTaskQueue->queue(
                [this, info_] {
                _client->setInfo(info_);
            });
        }
    }

    void Client::Impl::send(Buffer buffer) 
    {
        assert(nullptr != _asyncTaskQueue);

        _asyncTaskQueue->queue(
            [this, buffer] {
            _client->send(std::move(buffer));
        });
    }

    void Client::Impl::connectCallback(const std::string & serverInfo, protocol::Client&) 
    {
        _observer.notifyConnectedServer(serverInfo);
    }

    void Client::Impl::disconnectCallback(protocol::Client&) 
    {
        _observer.notifyServerDisconnected();
    }

    void Client::Impl::messageArrivedCallback(const Buffer & buffer, protocol::Client&) 
    {
        if (_packetAssembly(buffer)) {
            _observer.notifyMessageArrive(_packetAssembly.fetch());
        }
    }
}