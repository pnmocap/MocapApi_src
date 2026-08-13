#include <cassert>
#include "server.h"


namespace libdu {
    namespace protocol {

        void Server::tDelegate::noitifySessionConnected(RemoteClient client)
        {
            if (nullptr != _pfClientConnectedCallback) {
                (_observer.*_pfClientConnectedCallback)(client);
            }
        }

        void Server::tDelegate::noitifySessionDisconnected(RemoteClient client) 
        {
            if (nullptr != _pfClientDisconnectedCallback) {
                (_observer.*_pfClientDisconnectedCallback)(client);
            }
        }

        void Server::tDelegate::notifyMessageArrived(const Buffer & buf, RemoteClient client)
        {
            if (nullptr != _pfMessageArrivedCallback) {
                (_observer.*_pfMessageArrivedCallback)(buf, client);
            }
        }

        Server::Server(void) 
            : _command_udp()
            , _message_udp()
            , _heart_bit_timer()
            , _frameNumber(1)
            , _isClosing(false)
        {}

        void Server::init(uv::Loop & loop_) 
        {
            _message_udp.init(loop_);
            _command_udp.init(loop_);
            _heart_bit_timer.init(loop_);
        }

        void Server::setInfo(const std::string & info_)
        {
            assert(info_.size() <= 64);

            _info = info_;
        }

        const std::string & Server::getInfo(void) const 
        {
            return _info;
        }

        void Server::open(const SERVER_CONNECT_PARAMS & connect_params) 
        {
            assert(connect_params.multicastAddress[0] == 0);

            uv::Udp::Endpoint epCommand;
            epCommand.address(uv::Udp::Address::from_string(connect_params.serverAddress));
            epCommand.port(connect_params.commandPort);

            uv::Udp::Endpoint epMessage;
            epMessage.address(uv::Udp::Address::from_string(connect_params.serverAddress));
            epMessage.port(connect_params.messagePort);

            _command_udp.bind(epCommand, 0);
            _message_udp.bind(epMessage, 0);

            _command_udp.startRecv(*this, 
                &Server::command_port_uv_udp_recv_cb);
        }

        MutableBuffer Server::package(const void * data, size_t size) 
        {
            auto buf = create_unversal_data_packet(generateFrameNumber(), 
                data, size);
            buf[0] |= uint8_t(eServerFlag);
            return std::move(buf);
        }

        void Server::send(Buffer buf)
        {
            for (auto clients : _clients) {
                send(buf, clients->getEndpoint());
            }
        }

        void Server::send(const std::vector<Buffer> & vBufs) 
        {
            for (auto clients : _clients) {
                send(vBufs, clients->getEndpoint());
            }
        }

        void Server::send(const std::vector<Buffer> & vBufs,
            const base::endpoint & ep) 
        {
            uv::Udp::Send send_;
            for (auto buf :vBufs){
                send_.addData(buf);
            }
            _command_udp.send(std::move(send_), ep,
                *this, &Server::sendCallback);
        }

        void Server::send(Buffer buf, const base::endpoint & ep) 
        {
            uv::Udp::Send send_;
            _command_udp.send(std::move(send_), std::move(buf), ep, 
                *this, &Server::sendCallback);
        }

        void Server::send(Buffer buf, RemoteClient remoteClient) 
        {
            send(std::move(buf), remoteClient.getEndpoint());
        }

        uint64_t Server::generateFrameNumber()
        {
            ++_frameNumber;
            if (_frameNumber > 0x0000ffffffffffffl) {
                _frameNumber = 1;
            }
            return _frameNumber;
        }

        void Server::sendCallback(uv::Udp::Send send_, int status) 
        {
            assert(status == 0);
        }

        void Server::command_port_uv_udp_recv_cb(const Buffer & buf, const uv::Udp::Endpoint & ep, int flags) 
        {
            auto iter = _sessions.find(ep);
            if (iter != _sessions.end()) {
                iter->second->handleCommandMessage(buf, ep);
            }
            else {
                auto session = std::make_shared<Session>(*this);
                _sessions.emplace(ep, session);
                using Delegate = Session::DelegateT<Server>;
                Delegate delegate_(*this,
                    &Server::handleSessionConnected,
                    &Server::handleSessionDisconnected);
                delegate_._pfMessageArrivedCallback = &Server::handleSessionMessageArrived;
                session->setDelegate<Server>(delegate_);
                session->init(buf, ep);
            }
        }

        void Server::command_port_uv_udp_recv_err_cb(uint32_t err, const uv::Udp::Endpoint & ep) 
        {
            // Brian.Wang todo [29/09/2020] 
            assert(false);
        }

        void Server::close() 
        {
            _heart_bit_timer.close();
            _command_udp.stopRecv();
            if (_clients.empty()) {
                _command_udp.close();
                _message_udp.close();
            }
            else {
                _isClosing = true;
                auto buf = create_packet('R', 0, 0);
                buf[0] |= uint8_t(eServerFlag);
                uv::Udp::Send send_;
                for (int i = 0; i < 3; ++i) {
                    for (auto client : _clients) {
                        send_.addTarget(client->getEndpoint());
                    }
                }
                _message_udp.send(std::move(send_), buf,
                    *this, &Server::uv_send_reset_callback);
            }
        }

        Server::~Server() 
        {}

        void Server::uv_send_reset_callback(uv::Udp::Send req, int status) 
        {
            _command_udp.close();
            _message_udp.close();
        }

        void Server::handleSessionConnected(Session & session)
        {
            if (_clients.empty()) {
                _heart_bit_timer.start(*this, &Server::handleHeartbitTimer,
                    0, 1000);
            }
            else {
                MutableBuffer buf = create_heartbit_packet(_frameNumber);
                buf[0] |= uint8_t(eServerFlag);
                send(Buffer(buf), session.getEndpoint());
            }
            auto iter = std::find(_clients.begin(), _clients.end(), session.shared_from_this());
            if (iter == _clients.end()) {
                _clients.push_back(session.shared_from_this());
            }
            if (nullptr != _delegate) {
                _delegate->noitifySessionConnected(RemoteClient(session.shared_from_this()));
            }
        }

        void Server::handleSessionDisconnected(Session & session)
        {
            auto iter = std::find_if(_clients.begin(), _clients.end(), [&](std::shared_ptr<Session> session_) {
                return session_.get() == &session;
            });
            if (iter != _clients.end()) {
                _clients.erase(iter);
                if (nullptr != _delegate) {
                    _delegate->noitifySessionDisconnected(RemoteClient(session.shared_from_this()));
                }
            }
        }

        void Server::sendHandshakeMessage(const Session & session)
        {
            MutableBuffer connectionPacket;
            std::size_t offset_ = 0;
            connectionPacket.append(uint8_t(eServerFlag | eCID8Bytes));
            connectionPacket.append(session.getConnectionId()); //  [9/29/2020 brian.wang]
            connectionPacket.append(uint8_t(0));    // 帧序号 [9/29/2020 brian.wang]
            connectionPacket.append('c');   // 握手标记 [9/29/2020 brian.wang]
            uint8_t connectFlags = eVersionNum;
            if (!_info.empty()) {
                connectFlags |= eInfoString;
            }
            connectionPacket.append(connectFlags);
            connectionPacket.append(uint32_t(0));   // 版本号 [9/29/2020 brian.wang]
            if (!_info.empty()) {
                connectionPacket.append(static_cast<uint8_t>(_info.size()));
                connectionPacket.reserve(connectionPacket.size() + _info.size());
                connectionPacket.append(_info);
            }
            send(Buffer(std::move(connectionPacket)), session.getEndpoint());
        }

        void Server::handleSessionMessageArrived(const Buffer & buf,
            Session & session) 
        {
            if (nullptr != _delegate) {
                _delegate->notifyMessageArrived(buf, RemoteClient(session.shared_from_this()));
            }
        }

        void Server::handleHeartbitTimer(uv::Timer & timer) 
        {
            MutableBuffer buf = create_heartbit_packet(generateFrameNumber());
            buf[0] |= uint8_t(eServerFlag);
            for (auto clients : _clients) {
                send(Buffer(buf), clients->getEndpoint());
            }
        }

        RemoteClient::RemoteClient() 
            : _session()
        {}

        RemoteClient::RemoteClient(std::shared_ptr<Server::Session> session)
            : _session(session)
        {}

        RemoteClient::RemoteClient(const RemoteClient & other) 
            : _session(other._session)
        {}

        RemoteClient& RemoteClient::operator= (const RemoteClient & other) 
        {
            _session = other._session;
            return *this;
        }

        RemoteClient::RemoteClient(RemoteClient && other) 
            : _session(std::move(other._session))
        {}

        RemoteClient& RemoteClient::operator= (RemoteClient && other)
        {
            _session = std::move(other._session);
            return *this;
        }

        RemoteClient::~RemoteClient() 
        {}

        const base::endpoint & RemoteClient::getEndpoint(void) const 
        {
            assert(nullptr != _session);

            return _session->getEndpoint();
        }

        uint64_t RemoteClient::getConnectionId() const 
        {
            assert(nullptr != _session);

            return _session->getConnectionId();
        }

        std::size_t RemoteClient::tag()const
        {
            assert(nullptr != _session);

            return reinterpret_cast<std::size_t>(_session.get());
        }

        const std::string & RemoteClient::info() const 
        {
            assert(nullptr != _session);

            return _session->clientInfo();
        }
    }
}