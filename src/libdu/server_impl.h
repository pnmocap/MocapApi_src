#pragma once
#include "libdu.h"
#include <thread>
#include <atomic>
#include <future>
#include <unordered_map>
#include "protocol/server.h"
#include "base/uv_wrapper.h"
#include "base/async_task_queue.h"
#include "client_ref_impl.h"

namespace libdu {

    class Server::AsyncObserver::Impl 
    {
    public:

        Impl();

        Impl(const Impl & other);
                
        Impl& operator= (const Impl & other) = delete;
                
        Impl(Impl && other) = delete;
                
        Impl& operator= (Impl && other) = delete;

        ClientConnectedCallback _clientConnectedCallback;
        ClientDisconnectedCallback _clientDisconnectedCallback;
        ClientLostCallback _clientLostCallback;
        ErrorOccurredCallback _errorOccurredCallback;
        MessageArrivedCallback _messageArrivedCallback;
    };

    namespace internal {
        class ServerObserver
            : public Server::AsyncObserver
        {
        public:

            void notifyClientConnected(std::shared_ptr<ClientRef::Impl> client);

            void notifyClientDisconnected(std::shared_ptr<ClientRef::Impl> client);

            void notifyClientLost(std::shared_ptr<ClientRef::Impl> client);

            void notifyErrorOccurred(std::error_code error_);

            void notifyMessageArrived(const Buffer & buf,
                std::shared_ptr<ClientRef::Impl> client);

            ServerObserver();

            ServerObserver& operator= (Server::AsyncObserver && other);

            ServerObserver(const ServerObserver & other) = delete;

            ServerObserver& operator= (const ServerObserver & other) = delete;

            ServerObserver(ServerObserver && other) = delete;

            ServerObserver& operator= (ServerObserver && other) = delete;

            std::mutex _mutex;
        };
    }

    class Server::Impl 
        : public protocol::Server::Observer
    {
    public:

        Impl();

        ~Impl();

        void open(const SERVER_CONNECT_PARAMS & connect_params);

        void send(Buffer buffer);

        void send(Buffer buffer, protocol::RemoteClient endpoint_);

        void checkAndWaitInitFinish();

        void close();

        std::vector<ClientRef> clients(void);

        void setInfo(std::string info_);

        Impl(const Impl & other) = delete;
                
        Impl& operator= (const Impl & other) = delete;
                
        Impl(Impl && other) = delete;
                
        Impl& operator= (Impl && other) = delete;

        internal::ServerObserver _observer;

        std::unique_ptr<std::future<void>> _futureForServerInit;
        std::unique_ptr<uv::Loop> _loop;
        std::unique_ptr<protocol::Server> _server;

        std::unique_ptr<base::AsyncTaskQueue> _asyncTaskQueue;

        
        std::thread _thread;
        std::atomic_bool _isOpened;
        SERVER_CONNECT_PARAMS _serverConnectParams;

        std::mutex _mutexClientMap;
        std::unordered_map<std::size_t, std::shared_ptr<ClientRef::Impl>> _clientMap;
        std::string _info;

    private:
        void clientConnectedCallback(protocol::RemoteClient remoteClient);

        void clientDisconnectedCallback(protocol::RemoteClient remoteClient);

        void messageArrivedCallback(const Buffer &, protocol::RemoteClient remoteClient);

        template<typename NotifyFunc, typename ... Args>
        void notifyClientCallback(NotifyFunc fun, 
            protocol::RemoteClient remoteClient, Args... args)
        {
            std::shared_ptr<ClientRef::Impl> client;
            std::unique_lock<std::mutex> lock(_mutexClientMap);
            auto iter = _clientMap.find(remoteClient.tag());
            if (iter != _clientMap.end()) {
                client = iter->second;
            }
            else {
                client = std::make_shared<ClientRef::Impl>(remoteClient);
                auto pr = _clientMap.emplace(remoteClient.tag(), client);
                assert(pr.second);
            }
            lock.unlock();
            fun(args..., client);
        }

        void handleAsyncTasks(uv::Async &);

        void sendInternal(Buffer buffer);

    };
}