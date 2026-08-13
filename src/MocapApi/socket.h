#pragma once
#include <thread>
#include "base/uv_wrapper.h"
#include <future>
#include <unordered_map>
#include <list>
#include "MocapApi.h"

namespace MocapApi{
    using namespace libdu;

    class Socket
        : public uv::Async::Callable
        , public uv::Udp::Callable
        , public uv::Tcp::Callable
        , public uv::Timer::Callable
    {
    public:
        Socket();

        ~Socket();

        void openUdp(uint16_t localPort);

        void openUdp(const std::string& ip, uint16_t localPort);

        void openTcp(const std::string & ip, 
            uint16_t port);

        void setUdpServer(const std::string & ip, 
            uint16_t port);

        void close();

        std::string getAddressIP();

        class Observer 
        {
        public:
            using DataHandleProc = void(Observer::*)(const Buffer & buf);
        };

        template<typename ObserverType>
        void setDelegate(ObserverType& observer,
            void(ObserverType::*dataHandleProc)(const Buffer & buf))
        {
            _observerStruct = std::make_unique<OBSERVER_STRUCT>(*reinterpret_cast<Observer*>(&observer),
                static_cast<Observer::DataHandleProc>(dataHandleProc));
        }

        template<typename Callback>
        void setErrorCallback(Callback errorCallback)
        {
            _errorCallback = std::move(errorCallback);
        }

        void postMessage(Buffer msg, std::function<void(EMCPError)> callback);

    private:
        std::thread _thread;
        std::atomic<bool> _isOpened;
        std::atomic<bool> _isClosing;
        std::unique_ptr<uv::Loop> _loop;
        std::unique_ptr<uv::Async> _closeAsync;
        std::unique_ptr<uv::Async> _postedAsync;
        std::unique_ptr<std::future<void>> _futureFinishInit;
        std::unique_ptr<std::promise<void>> _promiseFinishInit;
        std::unique_ptr<uv::Udp> _udp;
        std::unique_ptr<uv::Tcp> _tcp;
        struct OBSERVER_STRUCT 
        {
            OBSERVER_STRUCT(Observer & observer,
                Observer::DataHandleProc dataHandleProc)
                : _observer(observer)
                , _dataHandleProc(dataHandleProc)
            {}

            void handleData(const Buffer & buf) 
            {
                if (nullptr != _dataHandleProc) {
                    (_observer.*_dataHandleProc)(buf);
                }
            }

            Observer & _observer;
            Observer::DataHandleProc _dataHandleProc;
        };
        std::unique_ptr<OBSERVER_STRUCT> _observerStruct;
        std::function<void(EMCPError error)> _errorCallback;
        std::unique_ptr<uv::Timer> _reconnectTimer;
        std::unique_ptr<uv::Tcp::Endpoint> _tcpServerEndpoint;
        std::unique_ptr<uv::Udp::Endpoint> _udpServierEndpoint;
        uv::Tcp::Connect _connectServerEndpoint;

        std::unordered_map<uint32_t, std::function<void(EMCPError)>> _udpHandlers;
        std::unordered_map<uint32_t, std::function<void(EMCPError)>> _tcpHandlers;

        struct POSTED 
        {
            Buffer _message;
            std::function<void(EMCPError)> _callback;
        };

        std::mutex _mutexPosted;
        std::list<std::shared_ptr<POSTED>> _listPosted;

    private:

        void waitFinishInit();

        void handleClose(uv::Async & async_);

        void handlePosted(uv::Async& async_);

        void recvDataCallback(const Buffer&,
            const uv::Udp::Endpoint &,
            int flags);

        void connectCallback (uv::Tcp::ConnectRef connect_, int status);

        void recvDataCallback(const Buffer & buf, int error);

        template<typename Fn0, typename Fn1>
        void openInternal(Fn0 && fn0, Fn1 && fn1)
        {
            assert(!_isOpened);
            assert(!_isClosing);
            assert(nullptr == _promiseFinishInit);
            assert(nullptr == _futureFinishInit);
            _isOpened = true;
            _promiseFinishInit = std::make_unique<std::promise<void>>();
            _futureFinishInit = std::make_unique<std::future<void>>(_promiseFinishInit->get_future());
            _thread = std::thread([this, fn0, fn1] {
                _loop = std::make_unique<uv::Loop>();
                _closeAsync = std::make_unique<uv::Async>();
                _postedAsync = std::make_unique<uv::Async>();
                _loop->init();
                _closeAsync->init(*_loop, *this,
                    &Socket::handleClose);
                _postedAsync->init(*_loop, *this, 
                    &Socket::handlePosted);
                _promiseFinishInit->set_value();

                auto er = fn0(*_loop);
                if (er == Error_None) {
                    _loop->run();
                }
                else {
                    if (_errorCallback) {
                        _errorCallback(er);
                    }
                    handleClose(*_closeAsync);
                    _closeAsync->close();
                    _loop->run();
                }
                _loop->close();
                fn1();
                _udp = nullptr;

                _loop = nullptr;
                _closeAsync = nullptr;
                
                _isClosing = false;
                _isOpened = false;
            });
        }

        void reconnectTimerCallback(uv::Timer & timer);

        void udpSendCallback(uv::Udp::Send send_, int bytes_);

        void udpErrorOnSendCallback(const uv::Udp::Send&, const uv::Udp::Endpoint&, int err);

        void tcpWriteCallback(uv::Tcp::Write, int status);
    };
}
