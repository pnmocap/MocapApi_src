#pragma once
#include <memory>
#include "../libdu.h"
#include "base/uv_wrapper.h"

namespace libdu {
    namespace protocol {

        class Client
            : public uv::Udp::Callable
            , public uv::Timer::Callable
        {
        public:

            Client();

            ~Client();

            void init(uv::Loop & loop_);

            void open(const CLIENT_CONNECT_PARAMS & connect_params);

            void setInfo(const std::string & info);

            const std::string & getInfo(void) const;

            const std::string & getServerInfo(void) const 
            {
                return _serverInfo;
            }

            MutableBuffer package(const void * data, size_t size);

            void send(Buffer buf);

            void close();

            bool isConnected(void) const 
            {
                return _connected;
            }

            class Observer {
            public:

                using ConnectCallback = void (Observer::*)(const std::string & serverInfo, Client& );

                using DisconnectCallback = void (Observer::*)(Client&);

                using MessageArrivedCallback = void(Observer::*)(const Buffer &, Client&);
            };

            template<class tObserver>
            struct DelegateT 
            {
                using ConnectCallback = void (tObserver::*)(const std::string &,  Client&);

                using DisconnectCallback = void (tObserver::*)(Client&);

                using MessageArrivedCallback = void (tObserver::*)(const Buffer &, Client&);
                
                DelegateT(tObserver & observer,
                    ConnectCallback connectCallback,
                    DisconnectCallback disconnectCallback,
                    MessageArrivedCallback messageArrivedCallback)
                    : _observer(observer)
                    , _connectCallback(connectCallback)
                    , _disconnectCallback(disconnectCallback)
                    , _messageArrivedCallback(messageArrivedCallback)
                {}

                tObserver & _observer;

                ConnectCallback _connectCallback;

                DisconnectCallback _disconnectCallback;

                MessageArrivedCallback _messageArrivedCallback;

                DelegateT(const DelegateT & other) = delete;
                        
                DelegateT& operator= (const DelegateT & other) = delete;
                        
                DelegateT(DelegateT && other) = delete;
                        
                DelegateT& operator= (DelegateT && other) = delete;
            };

            template<class tObserver>
            void setDelegate(const DelegateT<tObserver> & delegate_) 
            {
                _delegate = std::make_unique<tDelegate>(
                    reinterpret_cast<Observer&>(delegate_._observer),
                    static_cast<Observer::ConnectCallback>(delegate_._connectCallback),
                    static_cast<Observer::DisconnectCallback>(delegate_._disconnectCallback),
                    static_cast<Observer::MessageArrivedCallback>(delegate_._messageArrivedCallback));
            }

            Client(const Client & other) = delete;
                    
            Client& operator= (const Client & other) = delete;
                    
            Client(Client && other) = delete;
                    
            Client& operator= (Client && other) = delete;

        private:
            uv::Udp _udp;
            uv::Timer _heart_bit_timer;
            uv::Udp::Endpoint _server_sock_addr;
            uint64_t _frameNumber;
            std::string _serverInfo;
            std::string _info;
            struct tDelegate 
            {
                tDelegate(Observer & observer,
                    Observer::ConnectCallback connectCallback,
                    Observer::DisconnectCallback disconnectCallback,
                    Observer::MessageArrivedCallback messageArrivedCallback)
                    : _observer(observer)
                    , _connectCallback(connectCallback)
                    , _disconnectCallback(disconnectCallback)
                    , _messageArrivedCallback(messageArrivedCallback)
                {}

                void notifyConnected(const std::string & serverInfo, Client & client)
                {
                    if (nullptr != _connectCallback) {
                        (_observer.*_connectCallback)(serverInfo, client);
                    }
                }

                void notifyDisconnected(Client & client) 
                {
                    if (nullptr != _disconnectCallback) {
                        (_observer.*_disconnectCallback)(client);
                    }
                }

                void notifyMessageArrived(const Buffer & data, Client & client)
                {
                    if (nullptr != _messageArrivedCallback) {
                        (_observer.*_messageArrivedCallback)(data, client);
                    }
                }

                Observer & _observer;

                Observer::ConnectCallback _connectCallback;

                Observer::DisconnectCallback _disconnectCallback;

                Observer::MessageArrivedCallback _messageArrivedCallback;
            };
            std::unique_ptr<tDelegate> _delegate;
            bool _connected;

            uint64_t generateFrameNumber();

            void uv_heart_bit_timer_cb(uv::Timer & timer);

            void uv_udp_send_cb(uv::Udp::Send req, int status);

            void uv_send_reset_callback(uv::Udp::Send req, int status);

            void serverDataRecv(const Buffer & data, const uv::Udp::Endpoint & ep, int flags);

            void serverErrorRecv(uint32_t error, const uv::Udp::Endpoint & ep);

            void handshake(const Buffer & data, std::size_t offset_);

            void handleNormalPacket(const Buffer & data);

            void handleDataPacket(const Buffer & data);
        };

    }
}