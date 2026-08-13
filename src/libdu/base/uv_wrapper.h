#pragma once
#include <memory>
#include <stdexcept>
#include <type_traits>
#include "boostex.h"
#include "libdu.h"
#include <uv.h>
#include "ref.hpp"
#pragma warning (push)
#pragma warning (disable:4407)

namespace libdu {
    namespace uv {

        class Error : public std::runtime_error {
        public:
            Error(int err);
        };

        class Loop 
        {
        public:
            Loop();

            ~Loop();

            void init();

            int runOnce(void);

            int run(void);

            int runNoWait(void);

            void close();

            bool isAlive(void) const;

            Loop(const Loop & other) = delete;
                    
            Loop& operator= (const Loop & other) = delete;
                    
            Loop(Loop && other) = delete;
                    
            Loop& operator= (Loop && other) = delete;

            class Impl;

            Impl * impl(void) const;

        private:
            std::unique_ptr<Impl> _impl;
        };

        class Udp {
        public:

            Udp();

            ~Udp();

            void init(Loop & );

            void close(void);

            using Endpoint = boost::asio::ip::udp::endpoint;

            using Address = boost::asio::ip::address_v4;

            int bind(const Endpoint & ep, unsigned int flags);

            class Send {
            public:
                Send();

                ~Send();

                Send(Send && other);
                        
                Send& operator= (Send && other);

                void addTarget(const Endpoint & ep);

                void addData(Buffer buf);

                uint64_t tag(void) const;

                Send(const Send & other) = delete;

                Send& operator= (const Send & other) = delete;

                class Impl;

                Impl * impl(void) const;

            private:

                friend class Udp;

                std::unique_ptr<Impl> _impl;

                explicit Send(std::unique_ptr<Impl> impl_);
            };

            class Callable {
            public:
                using RecvCallback = void (Callable::*)(const Buffer&, 
                    const Endpoint &, 
                    int flags   /* > 0 : error ; == 0 : ; >0 : UV_UDP_PARTIAL */);
                using SendCallback = void (Callable::*)(Send, int);
                using ErrorOnSendCallback = void (Callable::*)(const Send & , const Endpoint &, int);
            };

            template<typename _RelDataRecv>
            void startRecv(_RelDataRecv & dataRecv,
                void (_RelDataRecv::*recvCallback)(const Buffer&, const Endpoint &, int flags))
            {
                static_assert(!std::is_polymorphic<_RelDataRecv>::value);

                startRecvInternal(*reinterpret_cast<Callable*>(&dataRecv),
                    static_cast<Callable::RecvCallback>(recvCallback));
            }

            void stopRecv(void);
            std::string getAddressIP();

            template<typename _RelDataSend>
            void send(Buffer buf, const Endpoint & ep, _RelDataSend & dataSend,
                void (_RelDataSend::*sendCallback)(Send, int)) 
            {
                Send send_;
                send_.addData(buf);
                send_.addTarget(ep);
                send(std::move(send_), dataSend, sendCallback);
            }

            template<typename _RelDataSend>
            void send(Send send_, Buffer buf, const Endpoint & ep, _RelDataSend & dataSend,
                void (_RelDataSend::*sendCallback)(Send, int)) 
            {
                send_.addData(buf);
                send_.addTarget(ep);
                send(std::move(send_), dataSend, sendCallback);
            }

            template<typename _RelDataSend>
            void send(Send send_, const Endpoint & ep, _RelDataSend & dataSend,
                void (_RelDataSend::*sendCallback)(Send, int)) 
            {
                send_.addTarget(ep);
                send(std::move(send_), dataSend, sendCallback);
            }

            template<typename _RelDataSend>
            void send(Send send_, _RelDataSend & dataSend,
                void (_RelDataSend::*sendCallback)(Send, int),
                void (_RelDataSend::*errorOnSendCallback)(const Send & , const Endpoint &, int) = nullptr)
            {
                static_assert(!std::is_polymorphic<_RelDataSend>::value);

                sendInternal(std::move(send_), *reinterpret_cast <Callable*>(&dataSend),
                    static_cast<Callable::SendCallback>(sendCallback),
                    static_cast<Callable::ErrorOnSendCallback>(errorOnSendCallback));
            }

            template<typename _RelDataSend>
            void send(Send send_, Buffer buf, _RelDataSend & dataSend,
                void (_RelDataSend::*sendCallback)(Send, int),
                void (_RelDataSend::*errorOnSendCallback)(const Send &, const Endpoint &, int) = nullptr)
            {
                static_assert(!std::is_polymorphic<_RelDataSend>::value);
                send_.addData(buf);
                sendInternal(std::move(send_), *reinterpret_cast <Callable*>(&dataSend),
                    static_cast<Callable::SendCallback>(sendCallback),
                    static_cast<Callable::ErrorOnSendCallback>(errorOnSendCallback));
            }

            Udp(const Udp & other) = delete;
                    
            Udp& operator= (const Udp & other) = delete;
                    
            Udp(Udp && other) = delete;
                    
            Udp& operator= (Udp && other) = delete;

            class Impl;

            Impl * impl(void) const;

        private:

            std::unique_ptr<Impl> _impl;

            void startRecvInternal(Callable & dataReceiver,
                Callable::RecvCallback recvCallback);

            void sendInternal(Send send_, Callable & dataSend,
                Callable::SendCallback sendCallback,
                Callable::ErrorOnSendCallback errorOnSendcallback);

        };

        class Timer 
        {
        public:
            Timer();

            ~Timer();

            void init(Loop & loop);

            void close(void);

            class Callable {
            public:
                using Callback = void (Callable::*)(Timer &);
            };

            template<typename _Callable>
            void start(_Callable & callable,
                void (_Callable::* callback)(Timer &),
                uint64_t timeout, uint64_t repeat) 
            {
                static_assert(!std::is_polymorphic<_Callable>::value);

                startInternal(*reinterpret_cast<Callable*>(&callable), 
                    static_cast<Callable::Callback>(callback), 
                    timeout, repeat);
            }

            void stop(void);

            void again(void);

            void setRepeat(uint64_t repeat);

            uint64_t getRepeat(void);

            Timer(const Timer & other) = delete;
                    
            Timer& operator= (const Timer & other) = delete;
                    
            Timer(Timer && other) = delete;
                    
            Timer& operator= (Timer && other) = delete;

            class Impl;

            Impl * impl(void) const;

        private:
            std::unique_ptr<Impl> _impl;

            void startInternal(Callable & callable, 
                Callable::Callback callback,
                uint64_t timeout, uint64_t repeat);
        };

        class Async 
        {
        public:
            Async();

            ~Async();

            class Callable 
            {
            public:
                using Callback = void (Callable::*)(Async &);
            };

            template<typename _Callable>
            void init(Loop & loop, _Callable & callable,
                void (_Callable::* callback)(Async&)) 
            {
                static_assert(!std::is_polymorphic<_Callable>::value);

                initInternal(loop, *reinterpret_cast<Callable*>(&callable),
                    static_cast<Callable::Callback>(callback));
            }

            void send(void);

            void close(void);

            Async(const Async & other) = delete;
                    
            Async& operator= (const Async & other) = delete;
                    
            Async(Async && other) = delete;
                    
            Async& operator= (Async && other) = delete;

            class Impl;

            Impl * impl(void) const;

        private:
            std::unique_ptr<Impl> _impl;

            void initInternal(Loop & loop, Callable & callable,
                Callable::Callback callback_);

        };

        class Tcp 
        {
        public:
            Tcp();

            ~Tcp();

            void init(Loop & loop, 
                uint32_t flags = AF_UNSPEC);

            void close(void);

            using Endpoint = boost::asio::ip::tcp::endpoint;

            using Address = boost::asio::ip::address_v4;

            void bind(const Endpoint & , uint32_t flags = 0);

            class Connect 
            {
            public:
                Connect();

                Connect(Connect && other);

                Connect& operator= (Connect && other);

                ~Connect();

                uint64_t tag() const;

                const Endpoint & server(void) const;

                Connect(const Connect & other) = delete;
                        
                Connect& operator= (const Connect & other) = delete;

                class Impl;

                Impl * impl() const;

                explicit Connect(std::shared_ptr<Impl> impl_);

            private:
                friend class Tcp;

                std::shared_ptr<Impl> _impl;

            };

            class ConnectRef 
            {
            public:

                ConnectRef();

                ConnectRef(const Connect & connect_);

                ~ConnectRef();

                Connect retain();

                ConnectRef(const ConnectRef & other);
                        
                ConnectRef& operator= (const ConnectRef & other);
                        
                ConnectRef(ConnectRef && other);
                        
                ConnectRef& operator= (ConnectRef && other);

                ConnectRef(std::weak_ptr<Connect::Impl> impl_);

            private:
                friend class Tcp;

                std::weak_ptr<Connect::Impl> _impl;
            };

            class Write 
            {
            public:
                Write();

                Write(Write && other);

                Write& operator= (Write && other);

                ~Write();

                void addData(Buffer buf);

                uint64_t tag() const;

                Write(const Write & other) = delete;
                        
                Write& operator= (const Write & other) = delete;

                class Impl;

                Impl * impl() const;

                explicit Write(std::unique_ptr<Impl> impl_);

            private:
                friend class Tcp;

                std::unique_ptr<Impl> _impl;

            };

            class Callable {
            public:
                using ConnectCallback = void (Callable::*)(ConnectRef connect_, int status);
                using WriteCallback = void(Callable::*)(Write write_, int status);
                using RecvCallback = void(Callable::*)(const Buffer&, int error);
            };

            template<typename _Callable>
            void connect(ConnectRef connect_, const Endpoint & endpoint_,
                _Callable & callable, void(_Callable::*connectCallback)(ConnectRef, int status))
            {
                connect(std::move(connect_), endpoint_,
                    *reinterpret_cast<Callable*>(&callable), 
                    static_cast<Callable::ConnectCallback>(connectCallback));
            }

            void accept(Tcp & client);

            template<typename _Callable>
            void startRead(_Callable & callable, void(_Callable::*recvCallback)(const Buffer&, int error)) 
            {
                startRead(*reinterpret_cast<Callable*>(&callable), 
                    static_cast<Callable::RecvCallback>(recvCallback));
            }

            void stopRead();
            
            template<typename _Callable>
            bool write(Write write_, Buffer buf,
                _Callable & callable, void(_Callable::*writeCallback)(Write, int status)) 
            {
                write_.addData(std::move(buf));
                return write(std::move(write_),
                    *reinterpret_cast<Callable*>(&callable),
                    static_cast<Callable::WriteCallback>(writeCallback));
            }

            template<typename _Callable>
            bool write(Write write_, Buffer buf, Tcp & client,
                _Callable & callable, void(_Callable::*writeCallback)(Write, int status))
            {
                write_.addData(std::move(buf));
                return write(std::move(write_), client,
                    *reinterpret_cast<Callable*>(&callable),
                    static_cast<Callable::WriteCallback>(writeCallback));
            }
            
            Tcp(const Tcp & other) = delete;
                    
            Tcp& operator= (const Tcp & other) = delete;
                    
            Tcp(Tcp && other) = delete;
                    
            Tcp& operator= (Tcp && other) = delete;

            class Impl;

            Impl * impl(void) const;

        private:
            std::unique_ptr<Impl> _impl;

        private:
            void connect(ConnectRef connect_, const Endpoint & endpoint_,
                Callable & callable, void(Callable::*connectCallback)(ConnectRef, int status));

            void startRead(Callable & callable, void(Callable::*recvCallback)(const Buffer&, int error));

            bool write(Write write, 
                Callable & callable, void(Callable::*writeCallback)(Write, int status));

            bool write(Write write, Tcp & client,
                Callable & callable, void(Callable::*writeCallback)(Write, int status));
        };
    }
}

#pragma warning (pop)