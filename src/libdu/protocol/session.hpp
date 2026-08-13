#pragma once

#include "base/endpoint"
#include "./buffer_impl.h"
#include "packet.h"
#include "base/uv_wrapper.h"

#pragma warning(push)
#pragma warning(disable:4407)

namespace libdu {
    namespace protocol {
        template<class Server>
        class SessionT 
            : public uv::Udp::Callable
            , public std::enable_shared_from_this<SessionT<Server>>
        {
            using Self = SessionT<Server>;

        public:
            explicit SessionT(Server & server_) 
                : _server(server_)
                , _connectionId(reinterpret_cast<uint64_t>(this))
                , _commandMesageHandleProc(nullptr)
                , _delegate(nullptr)
                , _clientInfo()
            {}

            ~SessionT() 
            {}

            void init(const Buffer & buf, const base::endpoint & ep)
            {
                _endpoint = ep;
                if ((buf[2] == 'h')) {
                    _commandMesageHandleProc = &Self::handleConnectionMessage;
                    _server.sendHandshakeMessage(*this);
                }
                else {
                    // Brian.Wang todo [25/09/2020] 
                    assert(false);
                }
            }

            void sendCallback(uv::Udp::Send send, int status) 
            {
                assert(status == 0);
            }

            void handleCommandMessage(const Buffer & buf, const base::endpoint & ep)
            {
                assert(nullptr != _commandMesageHandleProc);
                (this->*_commandMesageHandleProc)(buf, ep);
            }

            const base::endpoint & getEndpoint(void) const 
            {
                return _endpoint;
            }

            uint64_t getConnectionId() const
            {
                return _connectionId;
            }

            const std::string & clientInfo() const 
            {
                return _clientInfo;
            }

            class Observer 
            {
            public:

                using ConnectedCallback = void (Observer::*)(SessionT<Server> & session);

                using DisconnectedCallback = void (Observer::*)(SessionT<Server> & session);

                using MessageArrivedCallback = void (Observer::*)(const Buffer &, SessionT<Server> & session);

            };

            template<class tObserver>
            struct DelegateT {

                using ConnectedCallback = void (tObserver::*)(SessionT<Server> & session);

                using DisconnectedCallback = void (tObserver::*)(SessionT<Server> & session);

                using MessageArrivedCallback = void (tObserver::*)(const Buffer &, SessionT<Server> & session);

                explicit DelegateT(tObserver & observer,
                    ConnectedCallback connectedCallback = nullptr,
                    DisconnectedCallback disconnectedCallback = nullptr)
                    : _observer(observer)
                    , _pfConnectedCallback(connectedCallback)
                    , _pfDisconnectedCallback(disconnectedCallback)
                {}

                tObserver & _observer;

                ConnectedCallback _pfConnectedCallback;

                DisconnectedCallback _pfDisconnectedCallback;

                MessageArrivedCallback _pfMessageArrivedCallback;

                DelegateT(const DelegateT & other) = delete;
                        
                DelegateT& operator= (const DelegateT & other) = delete;
                        
                DelegateT(DelegateT && other) = delete;
                        
                DelegateT& operator= (DelegateT && other) = delete;
            };

            template<typename tObserver>
            void setDelegate(const DelegateT<tObserver> & delegate_) 
            {
                _delegate = std::make_unique<Delegate>(
                    *reinterpret_cast<Observer*>(&delegate_._observer),
                    static_cast<typename Observer::ConnectedCallback>(delegate_._pfConnectedCallback),
                    static_cast<typename Observer::DisconnectedCallback>(delegate_._pfDisconnectedCallback));
                _delegate->_pfMessageArrivedCallback = static_cast<typename Observer::MessageArrivedCallback>(delegate_._pfMessageArrivedCallback);
            }

            SessionT(const SessionT & other) = delete;
                    
            SessionT& operator= (const SessionT & other) = delete;
                    
            SessionT(SessionT && other) = delete;
                    
            SessionT& operator= (SessionT && other) = delete;

        private:
            Server & _server;
            uint64_t _connectionId;

            struct Delegate 
            {
                explicit Delegate(Observer & observer,
                    typename Observer::ConnectedCallback connectedCallback = nullptr,
                    typename Observer::DisconnectedCallback disconnectedCallback = nullptr)
                    : _observer(observer)
                    , _pfConnectedCallback(connectedCallback)
                    , _pfDisconnectedCallback(disconnectedCallback)
                    , _pfMessageArrivedCallback(nullptr)
                {}


                void notifyConnected(SessionT<Server> & session)
                {
                    if (nullptr != _pfConnectedCallback) {
                        (_observer.*_pfConnectedCallback)(session);
                    }
                }

                void notifyDisconnected(SessionT<Server> & session) 
                {
                    if (nullptr != _pfDisconnectedCallback) {
                        (_observer.*_pfDisconnectedCallback)(session);
                    }
                }

                void notifyMessageArrived(const Buffer & buf, SessionT<Server> & session) 
                {
                    if (nullptr != _pfMessageArrivedCallback) {
                        (_observer.*_pfMessageArrivedCallback)(buf, session);
                    }
                }

                Observer & _observer;

                typename Observer::ConnectedCallback _pfConnectedCallback;

                typename Observer::DisconnectedCallback _pfDisconnectedCallback;

                typename Observer::MessageArrivedCallback _pfMessageArrivedCallback;
            };

            std::unique_ptr<Delegate> _delegate;

            base::endpoint _endpoint;

            std::string _clientInfo;

            void (Self::* _commandMesageHandleProc)(const Buffer & buf, const base::endpoint & ep);

            void handleConnectedMessage(const Buffer & buf, const base::endpoint & /*ep*/) 
            {
                auto offset = get_packet_frame_number_size(buf) + get_packet_frme_tag_size(buf) + 1;
                auto connectedPacketFlags = static_cast<uint8_t>(buf[offset]);
                _clientInfo.clear();
                ++offset;
                if (connectedPacketFlags & eInfoString) {
                    _clientInfo.resize(static_cast<uint8_t>(buf[offset++]));
                    buf[offset].copyTo(&_clientInfo[0], _clientInfo.size());
                }
                if (nullptr != _delegate) {
                    _delegate->notifyConnected(*this);
                }
            }

            void handleConnectionMessage(const Buffer & buf, const base::endpoint & ep) 
            {
                switch (get_packet_frme_tag(buf))
                {
                case 'h':
                    _commandMesageHandleProc = &Self::handleConnectionMessage;
                    break;
                case 'c':
                    handleConnectedMessage(buf, ep);
                    break;
                case 'D':
                    if (nullptr != _delegate) {
                        _delegate->notifyMessageArrived(buf, *this);
                    }
                    break;
                case 'R':
                    if (nullptr != _delegate) {
                        _delegate->notifyDisconnected(*this);
                    }
                    break;
                default:
                    //// Brian.Wang todo [09/10/2020] 
                    assert(false);
                    break;
                }
            }
        };
    }
}

#pragma warning(pop)