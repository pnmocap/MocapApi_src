#pragma once
#include <uv.h>
#include "../libdu.h"
#include <unordered_set>
#include <unordered_map>
#include "session.hpp"
#include "base/uv_wrapper.h"

#include <list>

namespace libdu {
    namespace protocol {

        class RemoteClient;
        
        class Server 
            : public uv::Udp::Callable
            , public uv::Timer::Callable
            , public SessionT<Server>::Observer
        {
        public:

            using Session = SessionT<Server>;

            Server(void);

            void init(uv::Loop & loop_);

            void open(const SERVER_CONNECT_PARAMS & connect_params);

            void close();

            MutableBuffer package(const void * data, size_t size);

            void send(Buffer buf);

            void send(const std::vector<Buffer> & vBufs);

            void send(const std::vector<Buffer> & vBufs, 
                const base::endpoint & ep);

            void send(Buffer buf, const base::endpoint & ep);

            void send(Buffer buf, RemoteClient remoteClient);

            class Observer 
            {
            public:
                using ClientConnectedCallback = void (Observer::*)(RemoteClient);

                using ClientDisconnectedCallback = void (Observer::*)(RemoteClient);

                using MessageArrivedCallback = void (Observer::*)(const Buffer &, RemoteClient);
            };

            template<class tObserver>
            struct DelegateT 
            {
                using ClientConnectedCallback = void (tObserver::*)(RemoteClient);

                using ClientDisconnectedCallback = void (tObserver::*)(RemoteClient);

                using MessageArrivedCallback = void (tObserver::*)(const Buffer &, RemoteClient);

                DelegateT(tObserver & observer)
                    : _observer(observer)
                    , _pfClientConnectedCallback(nullptr)
                    , _pfClientDisconnectedCallback(nullptr)
                    , _pfMessageArrivedCallback(nullptr)
                {}

                tObserver & _observer;

                ClientConnectedCallback _pfClientConnectedCallback;

                ClientDisconnectedCallback _pfClientDisconnectedCallback;

                MessageArrivedCallback _pfMessageArrivedCallback;

            };

            template<class tObserver>
            void setDelegate(const DelegateT<tObserver> & delegate_) 
            {
                _delegate = std::make_unique<tDelegate>(delegate_._observer);
                _delegate->_pfClientConnectedCallback = static_cast<Observer::ClientConnectedCallback>(delegate_._pfClientConnectedCallback);
                _delegate->_pfClientDisconnectedCallback = static_cast<Observer::ClientDisconnectedCallback>(delegate_._pfClientDisconnectedCallback);
                _delegate->_pfMessageArrivedCallback = static_cast<Observer::MessageArrivedCallback>(delegate_._pfMessageArrivedCallback);
            }

            void setInfo(const std::string & info_);

            const std::string & getInfo(void) const;

            void sendHandshakeMessage(const Session & session);

            uint64_t generateFrameNumber();

            ~Server();

            Server(const Server & other) = delete;
                    
            Server& operator= (const Server & other) = delete;
                    
            Server(Server && other) = delete;
                    
            Server& operator= (Server && other) = delete;

        private:
            uv::Udp _command_udp;
            uv::Udp _message_udp;
            uv::Timer _heart_bit_timer;
            std::list<std::unique_ptr<buffer_t>> _buffers;
            std::unordered_map<base::endpoint, std::shared_ptr<Session>> _sessions;

            std::list<std::shared_ptr<Session>> _clients;

            struct tDelegate 
            {
                explicit tDelegate(Observer & callable)
                    : _observer(callable)
                    , _pfClientConnectedCallback(nullptr)
                    , _pfClientDisconnectedCallback(nullptr)
                    , _pfMessageArrivedCallback(nullptr)
                {
                }

                void noitifySessionConnected(RemoteClient client);

                void noitifySessionDisconnected(RemoteClient client);

                void notifyMessageArrived(const Buffer & buf, RemoteClient client);

                Observer & _observer;
                Observer::ClientConnectedCallback _pfClientConnectedCallback;
                Observer::ClientDisconnectedCallback _pfClientDisconnectedCallback;
                Observer::MessageArrivedCallback _pfMessageArrivedCallback;
            };
            std::unique_ptr<tDelegate> _delegate;
            std::string _info;
            uint64_t _frameNumber;
            bool _isClosing;

            void command_port_uv_udp_recv_cb(const Buffer & buf, const uv::Udp::Endpoint & ep, int flags);

            void command_port_uv_udp_recv_err_cb(uint32_t err, const uv::Udp::Endpoint & ep);

            void sendCallback(uv::Udp::Send send_, int status);

            void handleSessionConnected(Session & session);

            void handleSessionDisconnected(Session & session);

            void handleSessionMessageArrived(const Buffer & buf, 
                Session & session);

            void handleHeartbitTimer(uv::Timer & timer);

            void uv_send_reset_callback(uv::Udp::Send req, int status);

        };

        class RemoteClient
        {
        public:

            RemoteClient();

            explicit RemoteClient(std::shared_ptr<Server::Session> session);

            ~RemoteClient();

            const base::endpoint & getEndpoint(void) const;

            uint64_t getConnectionId() const;

            const std::string & info() const;

            std::size_t tag()const;

            RemoteClient(const RemoteClient & other);
                    
            RemoteClient& operator= (const RemoteClient & other);
                    
            RemoteClient(RemoteClient && other);
                    
            RemoteClient& operator= (RemoteClient && other);

        private:
            std::shared_ptr<Server::Session> _session;
        };
    }
}