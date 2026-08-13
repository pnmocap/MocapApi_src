#include "client.h"
#include <cassert>
#include "packet.h"
#include "../buffer_impl.h"
#include <boost/core/ignore_unused.hpp>

namespace libdu {
    namespace protocol {

        Client::Client() 
            : _udp()
            , _heart_bit_timer()
            , _server_sock_addr()
            , _frameNumber(1)
            , _delegate(nullptr)
            , _connected(false)
        {}

        Client::~Client() 
        {}

        void Client::init(uv::Loop & loop_)
        {
            _udp.init(loop_);
            _heart_bit_timer.init(loop_);
        }

        void Client::open(const CLIENT_CONNECT_PARAMS & connect_params) 
        {
            uv::Udp::Endpoint ep;
            ep.address(uv::Udp::Address::from_string(connect_params.localAddress));
            _udp.bind(ep, 0);
            _heart_bit_timer.start(*this, &Client::uv_heart_bit_timer_cb, 0, 1000);
            _server_sock_addr.address(uv::Udp::Address::from_string(connect_params.serverAddress));
            _server_sock_addr.port(connect_params.commandPort);
            _udp.startRecv(*this, &Client::serverDataRecv);
        }

        void Client::setInfo(const std::string & info) 
        {
            assert(!_connected);
            _info = info;
        }

        const std::string & Client::getInfo(void) const 
        {
            return _info;
        }

        void Client::handleDataPacket(const Buffer & data) 
        {
            assert(_connected);
            if (nullptr != _delegate) {
                _delegate->notifyMessageArrived(data, *this);
            }
        }

        void Client::handleNormalPacket(const Buffer & data) 
        {
            switch (get_packet_frme_tag(data)) {
            case 'H':
                if (!_connected) {
                    if (nullptr != _delegate) {
                        _delegate->notifyConnected(_serverInfo, *this);
                    }
                    _connected = true;
                }
                break;
            case 'D':
                handleDataPacket(data);
                break;
            case 'R':
                if (_connected) {
                    _connected = false;
                    if (nullptr != _delegate) {
                        _delegate->notifyDisconnected(*this);
                    }
                }
                break;
            default:
                // Brian.Wang todo [11/10/2020] 
                assert(false);
                break;
            }
        }

        void Client::serverDataRecv(const Buffer & data, const uv::Udp::Endpoint & ep, int flags) 
        {
            auto f = data[0].operator libdu::Buffer();
            if (test_byte_flag(data[0], eServerFlag)) {
                if (test_byte_flag(data[0], eCID8Bytes)) {
                    uint64_t connectionId = data[1];
                    uint8_t fn = data[9];
                    if (data[10] == 'c') {
                        handshake(data, 11);
                    }
                }
                else if(data[0] == uint8_t(eServerFlag)){
                    handleNormalPacket(data);
                }
            }
            else {
                // Brian.Wang todo [29/09/2020] 
                assert(false);
            }
        }

        void Client::handshake(const Buffer & data, std::size_t offset_)
        {
            uint8_t flags = data[offset_++];
            if (test_byte_flag(flags, eVersionNum)) {
                if (data.size() > offset_) {
                    auto & subData = data[offset_];
                    if (subData.size() >= 4) {
                        uint32_t ver = subData;
                        offset_ += 4;
                    }
                    else {
                        // Brian.Wang todo [29/09/2020] 
                        assert(false);
                        goto end_proc;
                    }
                }
                else {
                    // Brian.Wang todo [29/09/2020] 
                    assert(false);
                    goto end_proc;
                }
            }
            _serverInfo.clear();
            if (test_byte_flag(flags, eInfoString)) {
                if (data.size() > offset_) {
                    auto len = static_cast<uint8_t>(data[offset_++]);
                    _serverInfo.resize(len);
                    data[offset_].copyTo(&_serverInfo[0],
                        _serverInfo.size());
                }
                else {
                    // Brian.Wang todo [29/09/2020] 
                    assert(false);
                    goto end_proc;
                }
            }

            end_proc:
            assert(_frameNumber < 255);
            MutableBuffer buf;
            buf.append(uint8_t(0));
            buf.append(static_cast<uint8_t>(_frameNumber));
            buf.append('c');
            if (!_info.empty()) {
                buf.append(uint8_t(eInfoString));
                buf.append(static_cast<uint8_t>(_info.size()));
                buf.append(_info);
            }
            else {
                buf.append(uint8_t(0));
            }
            _udp.send(std::move(buf), _server_sock_addr,
                *this, &Client::uv_udp_send_cb);
        }

        void Client::serverErrorRecv(uint32_t error, const uv::Udp::Endpoint & ep) 
        {
            // Brian.Wang todo [29/09/2020] 
            assert(false);
        }

        void Client::uv_heart_bit_timer_cb(uv::Timer & timer)
        {
            boost::ignore_unused(timer);
            
            MutableBuffer buf(3);
            static_cast<uint8_t&>(buf[0]) = 0;
            static_cast<uint8_t&>(buf[1]) = static_cast<uint8_t>(_frameNumber++);
            static_cast<uint8_t&>(buf[2]) = 'h';

            uv::Udp::Send send_;
            _udp.send(std::move(send_), 
                std::move(buf), _server_sock_addr, 
                *this, &Client::uv_udp_send_cb);
            assert(_frameNumber < 256);
        }

        void Client::uv_udp_send_cb(libdu::uv::Udp::Send send_, int status)
        {
            assert(status == 0);
        }

        void Client::close() 
        {
            _heart_bit_timer.close();
            _udp.stopRecv();
            auto buf = create_packet('R', 0, 0);
            _udp.send(buf, _server_sock_addr,
                *this, &Client::uv_send_reset_callback);
            _udp.send(buf, _server_sock_addr,
                *this, &Client::uv_send_reset_callback);
            _udp.send(buf, _server_sock_addr,
                *this, &Client::uv_send_reset_callback);
        }

        void Client::uv_send_reset_callback(uv::Udp::Send req, int status) 
        {
            _udp.close();
        }

        uint64_t Client::generateFrameNumber() 
        {
            ++_frameNumber;
            if (_frameNumber > 0x0000ffffffffffffl) {
                _frameNumber = 1;
            }
            return _frameNumber;
        }

        MutableBuffer Client::package(const void * data, size_t size) 
        {
            return create_unversal_data_packet(generateFrameNumber(),
                data, size);
        }

        void Client::send(Buffer buf) 
        {
            assert(_connected);
            uv::Udp::Send send_;
            _udp.send(std::move(send_),
                std::move(buf), _server_sock_addr,
                *this, &Client::uv_udp_send_cb);
            assert(_frameNumber < 256);
        }

    }
}