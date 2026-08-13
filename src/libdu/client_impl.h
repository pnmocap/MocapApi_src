#pragma once
#include "libdu.h"
#include "protocol/client.h"
#include <atomic>
#include "base/uv_wrapper.h"
#include "base/async_task_queue.h"
#include "protocol/packet.h"

namespace libdu {
    class Client::AsyncObserver::Impl 
    {
    public:
        Impl();

        Impl(const Impl & other);
                
        Impl& operator= (const Impl & other) = delete;
                
        Impl(Impl && other) = delete;
                
        Impl& operator= (Impl && other) = delete;

        ConnectedServerCallback _connectedServerCallback;

        ServerLostCallback _serverLostCallback;

        ServerDisconnectedCallback _serverDisconnectedCallback;

        ErrorOccurredCallback _errorOccurredCallback;

        MessageArriveCallback _messageArriveCallback;
    };

    namespace internal {
        class ClientObserver 
            : public Client::AsyncObserver 
        {
        public:

            ClientObserver();

            ClientObserver& operator= (Client::AsyncObserver && other);

            void notifyConnectedServer(const std::string & serverInfo);

            void notifyServerLost(void);

            void notifyServerDisconnected(void);

            void notifyErrorOccurred(std::error_code error );
            
            void notifyMessageArrive(const Buffer & buffer);

            ClientObserver(const ClientObserver & other) = delete;
                    
            ClientObserver& operator= (const ClientObserver & other) = delete;
                    
            ClientObserver(ClientObserver && other) = delete;
                    
            ClientObserver& operator= (ClientObserver && other) = delete;

        private:
            std::mutex _mutex;
        };
    }

    class Client::Impl 
        : public protocol::Client::Observer
    {
    public:

        Impl();

        ~Impl();

        void open(const CLIENT_CONNECT_PARAMS & connect_params);

        void checkAndWaitInitFinish();

        void close();

        void setInfo(std::string info_);

        void send(Buffer buffer);

        Impl(const Impl & other) = delete;
                
        Impl& operator= (const Impl & other) = delete;
                
        Impl(Impl && other) = delete;
                
        Impl& operator= (Impl && other) = delete;

        internal::ClientObserver _observer;
        std::unique_ptr<std::future<void>> _futureForServerInit;
        std::atomic_bool _isOpened;
        std::unique_ptr<uv::Loop> _loop;
        std::unique_ptr<protocol::Client> _client;
        std::unique_ptr<base::AsyncTaskQueue> _asyncTaskQueue;
        std::thread _thread;
        CLIENT_CONNECT_PARAMS _clientConnectParams;
        std::string _info;
        protocol::PacketAssembly _packetAssembly;

    private:
        void connectCallback(const std::string & serverInfo, protocol::Client&);

        void disconnectCallback(protocol::Client&);

        void messageArrivedCallback(const Buffer &, protocol::Client&);

    };
}