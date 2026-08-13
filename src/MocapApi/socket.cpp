#include "socket.h"
#include <fstream>

namespace MocapApi {
    Socket::Socket()
        : _thread()
        , _isOpened(false)
        , _isClosing(false)
        , _loop()
        , _reconnectTimer()

    {}

    Socket::~Socket()
    {
        if (_thread.joinable()) {
            _thread.join();
        }
    }

    void Socket::openUdp(uint16_t localPort)
    {
        openInternal([localPort, this](uv::Loop& loop) {
            _udp = std::make_unique<uv::Udp>();
            _udp->init(loop);
            uv::Udp::Endpoint ep;
            ep.port(localPort);
            EMCPError er = Error_None;
            switch (_udp->bind(ep, 0)) {
            case 0:
                _udp->startRecv(*this, &Socket::recvDataCallback);
                break;
            case UV_EADDRINUSE:
                er = Error_AddressInUse;
                break;
            default:
                assert(false);
                er = Error_NotSupported;
                break;
            }
            return er;
            },
            [this] {
                _udp = nullptr;
            });
    }
    void Socket::openUdp(const std::string& ip, uint16_t localPort) {
      openInternal(
          [ip, localPort, this](uv::Loop& loop) {
            _udp = std::make_unique<uv::Udp>();
            _udp->init(loop);
            uv::Udp::Endpoint ep;
            ep.address(uv::Udp::Address::from_string(ip.data()));
            ep.port(localPort);
            EMCPError er = Error_None;
            switch (_udp->bind(ep, 0)) {
              case 0:
                _udp->startRecv(*this, &Socket::recvDataCallback);
                break;
              case UV_EADDRINUSE:
                er = Error_AddressInUse;
                break;
              default:
                assert(false);
                er = Error_NotSupported;
                break;
            }
            return er;
          },
          [this] { _udp = nullptr; });
    }

    void Socket::setUdpServer(const std::string& ip,
        uint16_t port)
    {
        _udpServierEndpoint = std::make_unique<uv::Udp::Endpoint>();
        _udpServierEndpoint->address(uv::Udp::Address::from_string(ip.data()));
        _udpServierEndpoint->port(port);
    }

    void Socket::openTcp(const std::string& ip,
        uint16_t port)
    {
        openInternal([ip, port, this](uv::Loop& loop) {
            _tcp = std::make_unique<uv::Tcp>();
            _tcp->init(loop);

            _tcpServerEndpoint = std::make_unique<uv::Tcp::Endpoint>();
            _tcpServerEndpoint->port(port);
            _tcpServerEndpoint->address(uv::Tcp::Address::from_string(ip));
            _tcp->connect(_connectServerEndpoint, *_tcpServerEndpoint,
                *this, &Socket::connectCallback);
            return Error_None;
            },
            [this] {
                _tcp = nullptr;
            });
    }

    void Socket::handlePosted(uv::Async& async_)
    {
        decltype(_listPosted) listPosted;
        std::unique_lock<std::mutex> lock(_mutexPosted);
        listPosted.swap(_listPosted);
        lock.unlock();

        if (nullptr != _tcp) {
            std::for_each(listPosted.begin(), listPosted.end(),
                [this](auto& posted) {
                    uv::Tcp::Write write_;
                    auto writeTag = write_.tag();
                    if (_tcp->write(std::move(write_), std::move(posted->_message), *this,
                        &Socket::tcpWriteCallback)) {
                        _tcpHandlers.emplace(writeTag, std::move(posted->_callback));
                    }
                    else {
                        posted->_callback(Error_ServerNotReady);
                    }
                });
            goto end_proc;
        }
        else if (nullptr != _udp) {
            if (nullptr != _udpServierEndpoint) {
                std::for_each(listPosted.begin(), listPosted.end(),
                    [this](auto& posted) {
                        uv::Udp::Send send_;
                        _udpHandlers.emplace(send_.tag(),
                            std::move(posted->_callback));
                        _udp->send(std::move(send_), std::move(posted->_message),
                            *_udpServierEndpoint, *this, &Socket::udpSendCallback);
                    });
                goto end_proc;
            }
            else {
                goto error;
            }
        }
        else {
            goto error;
        }
    error:
        std::for_each(listPosted.begin(), listPosted.end(),
            [](auto& posted_) {
                posted_->_callback(Error_ClientNotReady);
            });

    end_proc:
        return;
    }

    void Socket::postMessage(Buffer msg, std::function<void(EMCPError)> callback)
    {
        auto posted = std::make_shared<POSTED>();
        posted->_message = std::move(msg);
        posted->_callback = std::move(callback);
        waitFinishInit();
        std::unique_lock<std::mutex> lock(_mutexPosted);
        _listPosted.push_back(posted);
        lock.unlock();
        _postedAsync->send();
    }

    void Socket::waitFinishInit()
    {
        if (nullptr != _futureFinishInit) {
            _futureFinishInit->wait();
            _futureFinishInit = nullptr;
            _promiseFinishInit = nullptr;
        }
    }

    void Socket::close()
    {
        if (!_isOpened) {
            return;
        }
        if (_isClosing) {
            return;
        }
        waitFinishInit();
        _closeAsync->send();
    }

    void Socket::handleClose(uv::Async& /*async_*/)
    {
        _closeAsync->close();
        _postedAsync->close();
        if (_reconnectTimer) {
            _reconnectTimer->stop();
            _reconnectTimer->close();
        }
        if (_udp) {
            _udp->stopRecv();
            _udp->close();
        }
        if (_tcp) {
            _tcp->stopRead();
            _tcp->close();
        }
    }

    std::string Socket::getAddressIP()
    {
        return _udp->getAddressIP();
    }

    namespace {
        void write_test_block(const Buffer& buf)
        {
            std::ofstream ofstrm("tcp_data.bin", std::ios::binary | std::ios::app);
            uint32_t size = buf.size();
            ofstrm.write(reinterpret_cast<const char*>(&size), sizeof(size));
            ofstrm.write(reinterpret_cast<const char*>(buf.data(buf.size())), buf.size());
            ofstrm.flush();
        }
    }

    void Socket::recvDataCallback(const Buffer& buf, int error)
    {
        if (error == 0) {
#if 0
            write_test_block(buf);
#endif
            if (nullptr != _observerStruct) {
                _observerStruct->handleData(buf);
            }
        }
        else {
            // Brian.Wang todo [18/11/2020] 
            assert(false);
        }
    }

    void Socket::recvDataCallback(const Buffer& buf,
        const uv::Udp::Endpoint& serverEndpoint,
        int flags)
    {
        if (flags >= 0) {
            if (nullptr != _observerStruct) {
                _observerStruct->handleData(buf);
            }
        }
        else {
            // Brian.Wang todo [02/11/2020] 
            assert(false);
        }
    }

    void Socket::connectCallback(uv::Tcp::ConnectRef connect_, int status)
    {
        if (status == 0) {
            _tcp->startRead(*this, &Socket::recvDataCallback);
            if (nullptr != _reconnectTimer) {
                _reconnectTimer->close();
                _reconnectTimer = nullptr;
            }
        }
        else {
            if (nullptr == _reconnectTimer) {
                _reconnectTimer = std::make_unique<uv::Timer>();
                _reconnectTimer->init(*_loop);
            }
            _reconnectTimer->start(*this, &Socket::reconnectTimerCallback, 1000, 0);
            _errorCallback(Error_ServerNotReady);
        }
    }

    void Socket::reconnectTimerCallback(uv::Timer& timer)
    {
        _tcp->connect(std::move(_connectServerEndpoint), *_tcpServerEndpoint,
            *this, &Socket::connectCallback);
    }

    void Socket::udpSendCallback(uv::Udp::Send send_, int bytes_)
    {
        auto iter = _udpHandlers.find(send_.tag());
        if (iter != _udpHandlers.end()) {
            iter->second((bytes_ == 0) ? Error_None : Error_UDP);
            _udpHandlers.erase(iter);
        }
        else {
            // log error [1/11/2022 Brian.Wang]
            assert(false);
        }
    }

    void Socket::udpErrorOnSendCallback(const uv::Udp::Send&, const uv::Udp::Endpoint&, int err)
    {
        // Brian.Wang todo [11/01/2022] 
        assert(false);
    }

    void Socket::tcpWriteCallback(uv::Tcp::Write write_, int status)
    {
        auto iter = _tcpHandlers.find(write_.tag());
        if (iter != _tcpHandlers.end()) {
            iter->second(status == 0 ? Error_None : Error_TCP);
            _tcpHandlers.erase(iter);
        }
        else {
            // log error [1/11/2022 Brian.Wang]
            assert(false);
        }
    }
}