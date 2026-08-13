#include "uv_wrapper.h"
#include <cassert>
#include <uv.h>
#include <spdlog/spdlog.h>
#include <list>

#include "buffer_impl.h"

#ifdef WIN32
#include <spdlog/sinks/msvc_sink.h>
#define platform_sink_st msvc_sink_st
#elif defined __ANDROID__
#include <spdlog/sinks/android_sink.h>
#define platform_sink_st android_sink_st
#else
#include <spdlog/sinks/stdout_color_sinks.h>
#define platform_sink_st stdout_color_sink_st
#endif

namespace libdu {
    namespace uv {

        namespace {
        
            std::shared_ptr<spdlog::logger> uv_log() 
            {
                auto l = spdlog::get("uv");
                if (!l) {
                    l = spdlog::create<spdlog::sinks::platform_sink_st>("uv");
                }
                return l;
            }

            std::shared_ptr<spdlog::logger> uv_null_log();

            template<typename Fn>
            void verify_uv(int r,
                const char * file,
                int line,
                const Fn && fn) 
            {
                if (r != 0) {
                    uv_log()->error("uv error : {} in {} {}", ::uv_strerror(r), file, line);
                    fn(r);
                }
            }

        }

#define VERIFY_UV(f)    \
    if(auto __r_ = (f);__r_!=0){\
        uv_log()->error("uv error : {} in {} {}", ::uv_strerror(__r_), __FILE__, __LINE__);\
        throw Error(__r_);\
    }

#define THROW_UV(er)\
    uv_log()->error("uv error : {} in {} {}", ::uv_strerror(er), __FILE__, __LINE__); \
    throw Error(er)

        Error::Error(int err) 
            : std::runtime_error(::uv_strerror(err))
        {}

        class Loop::Impl 
        {
        public:
            Impl() 
                : _uv({0})
            {}

            ~Impl() 
            {
            }

            Impl(const Impl & other) = delete;
                    
            Impl& operator= (const Impl & other) = delete;
                    
            Impl(Impl && other) = delete;
                    
            Impl& operator= (Impl && other) = delete;

            ::uv_loop_t _uv;
        };

        class Udp::Send::Impl 
        {
        public:
            Impl() 
                : _reqList()
                , _bufs()
                , _udp(nullptr)
                , _callbacks(nullptr)
            {}

            ~Impl() 
            {}

            Impl(const Impl & other) = delete;
                    
            Impl& operator= (const Impl & other) = delete;
                    
            Impl(Impl && other) = delete;
                    
            Impl& operator= (Impl && other) = delete;

            struct tReq 
            {
                explicit tReq(const Endpoint & ep) 
                    : _uv({ 0 })
                    , _target(ep)
                    , _returned(false)
                    , _sendObjImpl(nullptr)
                {}

                ~tReq() 
                {}

                tReq(const tReq & other) = delete;
                        
                tReq& operator= (const tReq & other) = delete;
                        
                tReq(tReq && other) = delete;
                        
                tReq& operator= (tReq && other) = delete;

                ::uv_udp_send_t _uv;
                Endpoint _target;
                bool _returned;
                Impl * _sendObjImpl;
            };

            std::list<std::unique_ptr<tReq>> _reqList;
            std::list<base::ref<buffer_t>> _bufs;
            Udp::Impl * _udp;

            struct tSendCallbacks {
                tSendCallbacks(Callable & callable_) 
                    : _callable(callable_)
                    , _sendCallback(nullptr)
                    , _errorOnSendcallback(nullptr)
                {}

                ~tSendCallbacks() = default;

                tSendCallbacks(const tSendCallbacks & other) = delete;
                        
                tSendCallbacks& operator= (const tSendCallbacks & other) = delete;
                        
                tSendCallbacks(tSendCallbacks && other) = delete;
                        
                tSendCallbacks& operator= (tSendCallbacks && other) = delete;

                void errorOnSendcallback(const Send & send_, const Endpoint & ep, int status)
                {
                    if (nullptr != _errorOnSendcallback) {
                        (_callable.*_errorOnSendcallback)(send_, ep, status);
                    }
                }

                void sendCallback(Send send_, int status) 
                {
                    if (nullptr != _sendCallback) {
                        (_callable.*_sendCallback)(std::move(send_), status);
                    }
                }

                Callable & _callable;
                Callable::SendCallback _sendCallback;
                Callable::ErrorOnSendCallback _errorOnSendcallback;
            };
            std::unique_ptr<tSendCallbacks> _callbacks;
        };

        class Udp::Impl 
        {
        public:
            Impl() 
                : _uv({0})
                , _recvCallbacks()
#if 0   // Brian.Wang todo [03/02/2021] 
                , _buffers()
#endif
            {}

            ~Impl() = default;

            Impl(const Impl & other) = delete;
                    
            Impl& operator= (const Impl & other) = delete;
                    
            Impl(Impl && other) = delete;
                    
            Impl& operator= (Impl && other) = delete;

            static void uv_alloc_cb(::uv_handle_t* handle, size_t suggested_size, ::uv_buf_t* buf) 
            {
                auto buff = buffer_t::createWithReserve(suggested_size);
                buf->base = buff->_buf;
                buf->len = static_cast<decltype(buf->len)>(buff->_reserve);

                buff.release();
            }

            std::string getAddressIP()
            {
                return addressIP;
            }

            static void uv_udp_recv_cb(::uv_udp_t* handle, ssize_t nread, const uv_buf_t* buf, const struct sockaddr* addr, unsigned flags) 
            {
                auto buff(buffer_t::get(buf->base, buf->len));
                if (nullptr == addr || 0 == nread) {
                    return;
                }
                const Endpoint & ep = *reinterpret_cast<const Endpoint*>(addr);

                assert(ep.size() == sizeof(struct sockaddr));

                if (nread > 0) {
                    buff->_size = nread;
                    auto self_ = reinterpret_cast<Impl*>(handle->data);
                    assert(nullptr != self_);
                    Buffer buf_(std::make_unique<Buffer::Impl>(buff));
                    self_->recvData(buf_, ep, flags);
#if 0// Brian.Wang todo [03/02/2021] 
                    self_->_buffers.push_back(buf_.impl()->buffer());
#endif
                }
                else {
                    auto self_ = reinterpret_cast<Impl*>(handle->data);
                    assert(nullptr != self_);
                    assert(std::numeric_limits<decltype(nread)>::min() >= std::numeric_limits<int>::min());
                    self_->recvData(Buffer(), ep, static_cast<int>(nread));
                }
            }

            static void uv_udp_send_cb(::uv_udp_send_t* uv_send_, int status) 
            {
                auto sendReq = reinterpret_cast<Udp::Send::Impl::tReq*>(uv_send_);
                assert(nullptr != sendReq->_sendObjImpl);
                Send sendObj(std::unique_ptr<Send::Impl>(sendReq->_sendObjImpl));
                assert(nullptr != sendReq->_sendObjImpl->_udp);
                assert(nullptr != sendReq->_sendObjImpl->_callbacks);
                assert(!sendReq->_returned);
                assert(!sendReq->_sendObjImpl->_reqList.empty());
                sendReq->_returned = true;
                if (status != 0) {
                    sendReq->_sendObjImpl->_callbacks->errorOnSendcallback(sendObj, sendReq->_target, status);
                }
                bool callSendCallback = true;
                for (auto & req_ : sendReq->_sendObjImpl->_reqList){
                    if (!req_->_returned) {
                        callSendCallback = false;
                        break;
                    }
                }
                if (callSendCallback) {
                    sendReq->_sendObjImpl->_callbacks->sendCallback(std::move(sendObj), status);
                }
                else {
                    sendObj._impl.release();
                }
            }

            static void uv_close_cb(::uv_handle_t* handle) 
            {
                auto udp_ = reinterpret_cast<Udp::Impl*>(handle);
                delete udp_;
            }

            void recvData(const Buffer & buf, const Endpoint & ep, int falgs) 
            {
                if (nullptr != _recvCallbacks) {
                    _recvCallbacks->recvData(buf, ep, falgs);
                    addressIP = ep.address().to_string();
                }
            }

            struct tRecvCallbacks {
                tRecvCallbacks(Callable & callable_)
                    : _callable(callable_)
                    , _recvCallback(nullptr)
                {}

                ~tRecvCallbacks() = default;

                tRecvCallbacks(const tRecvCallbacks & other) = delete;
                        
                tRecvCallbacks& operator= (const tRecvCallbacks & other) = delete;
                        
                tRecvCallbacks(tRecvCallbacks && other) = delete;
                        
                tRecvCallbacks& operator= (tRecvCallbacks && other) = delete;

                void recvData(const Buffer & buf, const Endpoint & ep, int flags) 
                {
                    if (nullptr != _recvCallback) {
                        (_callable.*_recvCallback)(buf, ep, flags);
                    }
                }

                Callable & _callable;
                void (Callable::*_recvCallback)(const Buffer&, const Endpoint &, int flags);
            };
            ::uv_udp_t _uv;
            std::unique_ptr<tRecvCallbacks> _recvCallbacks;

            std::string addressIP;
#if 0   // Brian.Wang todo [03/02/2021] 
            std::list<base::ref<buffer_t>> _buffers;
#endif
        };

        class Timer::Impl 
        {
        public:

            struct tCallback {
                tCallback(Callable & callable_) 
                    : _callable(callable_)
                    , _callback(nullptr)
                {}

                Callable & _callable;
                Callable::Callback _callback;

                void callback(Timer & timer_)
                {
                    if (nullptr != _callback) {
                        (_callable.*_callback)(timer_);
                    }
                }
            };

            Impl(Timer * self_) 
                : _uv({0})
                , _self(self_)
                , _callback(nullptr)
            {}

            void uv_timer_cb(void) 
            {
                if (nullptr != _self
                    && nullptr != _callback) {
                    _callback->callback(*_self);
                }
            }

            static void uv_timer_cb(::uv_timer_t* handle) 
            {
                auto self_ = reinterpret_cast<Timer::Impl*>(handle);
                self_->uv_timer_cb();
            }

            static void uv_close_cb(::uv_handle_t* handle) 
            {
                auto self_ = reinterpret_cast<Timer::Impl*>(handle);
                delete self_;
            }

            ::uv_timer_t _uv;
            Timer * _self;
            std::unique_ptr<tCallback> _callback;
        };

        class Async::Impl 
        {
        public:

            Impl()
                : _uv({ 0 })
                , _self(nullptr)
                , _callback()
            {}

            ~Impl() 
            {}

            Impl(const Impl & other) = delete;
                    
            Impl& operator= (const Impl & other) = delete;
                    
            Impl(Impl && other) = delete;
                    
            Impl& operator= (Impl && other) = delete;

            struct tCallback {

                tCallback(Callable & callable) 
                    : _callable(callable)
                    , _callback(nullptr)
                {}

                ~tCallback() = default;

                tCallback(const tCallback & other) = delete;
                        
                tCallback& operator= (const tCallback & other) = delete;
                        
                tCallback(tCallback && other) = delete;
                        
                tCallback& operator= (tCallback && other) = delete;

                void callback(Async & async_) 
                {
                    if (nullptr != _callback) {
                        (_callable.*_callback)(async_);
                    }
                }

                Callable & _callable;
                Callable::Callback _callback;
            };

            void uv_async_cb() 
            {
                if (nullptr != _self
                    && _callback) {
                    _callback->callback(*_self);
                }
            }

            static void uv_async_cb(::uv_async_t* handle) 
            {
                auto impl_ = reinterpret_cast<Impl*>(handle);
                impl_->uv_async_cb();
            }

            static void uv_close_cb(::uv_handle_t* handle) 
            {
                auto impl_ = reinterpret_cast<Impl*>(handle);
                delete impl_;
            }

            ::uv_async_t _uv;
            Async * _self;
            std::unique_ptr<tCallback> _callback;
        };

        class Tcp::Impl 
        {
        public:
            explicit Impl(Tcp * self_) 
                : _uv{0}
                , _self(self_)
                , _delegate()
            {}

            ~Impl() 
            {}

            static void uv_close_cb(::uv_handle_t * handle) 
            {
                auto tcp_ = reinterpret_cast<Tcp::Impl*>(handle);
                delete tcp_;
            }

            ::uv_tcp_t _uv;
            Tcp * _self;
            struct Delegate 
            {
                explicit Delegate(Callable & callable) 
                    : _callable(callable)
                    , _recvCallback(nullptr)
                {}

                void notify(Buffer&& buf, int error) 
                {
                    if (_recvCallback) {
                        (_callable.*_recvCallback)(buf, error);
                    }
                }

                Callable & _callable;

                Callable::RecvCallback _recvCallback;
            };

            static void uv_alloc_cb(::uv_handle_t* handle, size_t suggested_size, ::uv_buf_t* buf) 
            {
                auto buff = buffer_t::createWithReserve(suggested_size);
                buf->base = buff->_buf;
                buf->len = static_cast<decltype(buf->len)>(buff->_reserve);

                buff.release();
            }

            static void uv_read_cb(::uv_stream_t* stream, ssize_t nread, const ::uv_buf_t* recvBuf) 
            {
                if (recvBuf->len == 0)
                {
                    return;
                }
                auto buf(buffer_t::get(recvBuf->base, recvBuf->len));
                if (0 == nread) {
                    return;
                }
                Tcp::Impl * tcp = reinterpret_cast<Tcp::Impl*>(stream);

                if (nread > 0) {
                    buf->_size = nread;
                    auto bufObj = std::make_unique<Buffer::Impl>(buf);
                    if (tcp->_delegate) {
                        tcp->_delegate->notify(Buffer(std::move(bufObj)), 0);
                    }
                }
                else {
                    
                    if (tcp->_delegate) {
                        tcp->_delegate->notify(Buffer(), static_cast<int>(nread));
                    }
                }
            }

            std::unique_ptr<Delegate> _delegate;
        };

        class Tcp::Connect::Impl 
        {
        public:
            Impl() 
                : _connect{0}
                , _self()
                , _delegate()
                , _endpoint()
            {}

            struct Delegate 
            {
                explicit Delegate(Callable & callable) 
                    : _callable(callable)
                    , _connectCallback(nullptr)
                {}

                void notify(ConnectRef && connect_, int status)
                {
                    if (nullptr != _connectCallback) {
                        (_callable.*_connectCallback)(std::move(connect_), status);
                    }
                }

                Callable & _callable;
                Callable::ConnectCallback _connectCallback;
            };
            ::uv_connect_t _connect;
            std::shared_ptr<Impl> _self;
            std::unique_ptr<Delegate> _delegate;
            std::unique_ptr<Endpoint> _endpoint;
            

            static void uv_connect_cb(::uv_connect_t* req, int status) 
            {
                if (nullptr == req->handle->data) {
                    // stream closed [1/27/2021 brian.wang]
                    return;
                }
                auto c = std::move(reinterpret_cast<Tcp::Connect::Impl*>(req)->_self);
                if (nullptr != c->_delegate) {
                    c->_delegate->notify(Tcp::ConnectRef(c), status);
                }
            }

        };

        class Tcp::Write::Impl 
        {
        public:
            Impl() 
                : _write{0}
                , _bufs()
                , _server(nullptr)
                , _client(nullptr)
                , _delegate()
            {}

            ::uv_write_t _write;
            std::list<base::ref<buffer_t>> _bufs;
            Tcp * _server;
            Tcp * _client;

            struct Delegate 
            {
                explicit Delegate(Callable & callable) 
                    : _callable(callable)
                    , _writeCallback(nullptr)
                {}

                void noitify(Tcp::Write && write, int status)
                {
                    if (nullptr != _writeCallback) {
                        (_callable.*_writeCallback)(std::move(write), status);
                    }
                }

                Callable & _callable;
                Callable::WriteCallback _writeCallback;
            };
            std::unique_ptr<Delegate> _delegate;

            static void uv_write_cb(::uv_write_t* req, int status) 
            {
                std::unique_ptr<Tcp::Write::Impl> write_(reinterpret_cast<Tcp::Write::Impl*>(req));
                if (nullptr != write_->_delegate) {
                    write_->_delegate->noitify(Tcp::Write(std::move(write_)), status);
                }
            }

        };

        Loop::Loop() 
            : _impl(std::make_unique<Impl>())
        {}

        Loop::~Loop() 
        {
            const decltype(Impl::_uv) _UV_ = {0};
            if (::memcmp(&_UV_, &_impl->_uv, sizeof(_UV_) != 0)) {
                close();
            }
        }

        void Loop::init() 
        {
            assert(nullptr != _impl);

            VERIFY_UV(::uv_loop_init(&_impl->_uv));

            _impl->_uv.data = reinterpret_cast<decltype(_impl->_uv.data)>(_impl.get());
        }

        int Loop::runOnce() 
        {
            assert(nullptr != _impl);

            auto r = ::uv_run(&_impl->_uv, UV_RUN_ONCE);
            if (r >= 0) {
                return r;
            }
            else {
                VERIFY_UV(r);
                return r;
            }
        }

        int Loop::run()
        {
            assert(nullptr != _impl);
            auto r = ::uv_run(&_impl->_uv, UV_RUN_DEFAULT);
            if (r >= 0) {
                return r;
            }
            else {
                VERIFY_UV(r);
                return r;
            }
        }

        int Loop::runNoWait(void) 
        {
            assert(nullptr != _impl);

            assert(nullptr != _impl);

            auto r = ::uv_run(&_impl->_uv, UV_RUN_NOWAIT);
            if (r >= 0) {
                return r;
            }
            else {
                VERIFY_UV(r);
                return r;
            }
        }

        void Loop::close() 
        {
            assert(nullptr != _impl);
            VERIFY_UV(::uv_loop_close(&_impl->_uv));
            _impl->_uv.data = nullptr;
            ::memset(&_impl->_uv, 0, sizeof(_impl->_uv));
        }

        bool Loop::isAlive() const 
        {
            assert(nullptr != _impl);
            return 0 != ::uv_loop_alive(&_impl->_uv);
        }

        Loop::Impl * Loop::impl(void) const 
        {
            return _impl.get();
        }

        Udp::Send::Send()
            : _impl(std::make_unique<Impl>())
        {}

        Udp::Send::Send(std::unique_ptr<Impl> impl_) 
            : _impl(std::move(impl_))
        {}

        Udp::Send::~Send() 
        {}

        Udp::Send::Send(Send && other) 
            : _impl(std::move(other._impl))
        {
        }

        Udp::Send& Udp::Send::operator= (Send && other) 
        {
            _impl = std::move(other._impl);
            return *this;
        }

        void Udp::Send::addTarget(const Endpoint & ep) 
        {
            assert(nullptr != _impl);

            auto send_ = std::make_unique<Udp::Send::Impl::tReq>(ep);
            send_->_sendObjImpl = _impl.get();
            _impl->_reqList.push_back(std::move(send_));
        }

        void Udp::Send::addData(Buffer buf) 
        {
            assert(nullptr != _impl);
            assert(nullptr != buf.impl());
            assert(buf.impl()->size() > 0);

            _impl->_bufs.push_back(buf.impl()->buffer());
        }

        uint64_t Udp::Send::tag(void) const 
        {
            return reinterpret_cast<uint64_t>(_impl.get());
        }


        Udp::Send::Impl * Udp::Send::impl(void) const 
        {
            return _impl.get();
        }

        Udp::Udp() 
            : _impl(std::make_unique<Impl>())
        {}

        Udp::~Udp() 
        {}

        void Udp::init(Loop & loop)
        {
            assert(nullptr != _impl);
            assert(nullptr != loop.impl());

            VERIFY_UV(::uv_udp_init_ex(&loop.impl()->_uv,
                &_impl->_uv, AF_UNSPEC));
            _impl->_uv.data = reinterpret_cast<decltype(_impl->_uv.data)>(_impl.get());
        }

        int Udp::bind(const Endpoint & ep, unsigned int flags)
        {
            assert(nullptr != _impl);
            auto r = ::uv_udp_bind(&_impl->_uv, ep.data(), flags);
            if (    0 == r 
                ||  UV_EADDRINUSE == r) {
                return r;
            }
            else {
                THROW_UV(r);
            }
        }

        void Udp::close(void) 
        {
            auto impl_ = _impl.release();
            if (nullptr != impl_) {
                ::uv_close(reinterpret_cast<::uv_handle_t*>(&impl_->_uv),
                    &Impl::uv_close_cb);
                impl_->_uv.data = nullptr;
            }
        }

        void Udp::startRecvInternal(Callable & dataReceiver,
            Callable::RecvCallback recvCallback)
        {
            assert(nullptr != _impl);

            _impl->_recvCallbacks = std::make_unique<Impl::tRecvCallbacks>(dataReceiver);
            _impl->_recvCallbacks->_recvCallback = recvCallback;

            VERIFY_UV(::uv_udp_recv_start(&_impl->_uv,
                &Udp::Impl::uv_alloc_cb, &Udp::Impl::uv_udp_recv_cb));
           
        }

        std::string Udp::getAddressIP()
        {
            return _impl->getAddressIP();
        }


        void Udp::stopRecv(void) 
        {
            assert(nullptr != _impl);

            VERIFY_UV(::uv_udp_recv_stop(&_impl->_uv));
            _impl->_recvCallbacks = nullptr;
        }

        void Udp::sendInternal(Send send_, Callable & callable_,
            Callable::SendCallback sendCallback,
            Callable::ErrorOnSendCallback errorOnSendcallback) 
        {
            assert(nullptr != _impl);
            auto send__ = std::move(send_._impl).release();
            assert(!send__->_bufs.empty());
            assert(!send__->_reqList.empty());
            send__->_udp = _impl.get();
            std::vector<::uv_buf_t> bufs;
            bufs.resize(send__->_bufs.size());
            int index = 0;
            for (auto & buf_ : send__->_bufs){
                assert(buf_->_size > 0);
                bufs[index].base = buf_->_buf;
                bufs[index].len = static_cast<decltype(bufs[index].len)>(buf_->_size);
            }
            send__->_callbacks = std::make_unique<Send::Impl::tSendCallbacks>(callable_);
            send__->_callbacks->_sendCallback = sendCallback;
            send__->_callbacks->_errorOnSendcallback = errorOnSendcallback;
            for (auto & req_ : send__->_reqList) {
                req_->_returned = false;
                VERIFY_UV(::uv_udp_send(&req_->_uv, &_impl->_uv,
                    bufs.data(), static_cast<unsigned int>(bufs.size()), 
                    req_->_target.data(), &Impl::uv_udp_send_cb));
            }
        }

        Timer::Timer() 
            : _impl(std::make_unique<Impl>(this))
        {}

        Timer::~Timer() 
        {}

        void Timer::init(Loop & loop) 
        {
            assert(nullptr != _impl);
            assert(nullptr != loop.impl());

            VERIFY_UV(::uv_timer_init(&loop.impl()->_uv, 
                &_impl->_uv));
            _impl->_uv.data = reinterpret_cast<decltype(_impl->_uv.data)>(_impl.get());
        }

        void Timer::close(void) 
        {
            auto impl_ = _impl.release();
            if (nullptr != impl_) {
                ::uv_close(reinterpret_cast<::uv_handle_t*>(&impl_->_uv),
                    &Impl::uv_close_cb);
                impl_->_self = nullptr;
            }
        }

        void Timer::stop(void) 
        {
            assert(nullptr != _impl);

            VERIFY_UV(::uv_timer_stop(&_impl->_uv));
        }

        void Timer::again(void) 
        {
            assert(nullptr != _impl);

            VERIFY_UV(::uv_timer_again(&_impl->_uv));
        }

        void Timer::setRepeat(uint64_t repeat) 
        {
            assert(nullptr != _impl);

            ::uv_timer_set_repeat(&_impl->_uv, repeat);
        }

        uint64_t Timer::getRepeat(void) 
        {
            assert(nullptr != _impl);

            return ::uv_timer_get_repeat(&_impl->_uv);
        }

        Timer::Impl * Timer::impl(void) const 
        {
            return _impl.get();
        }

        void Timer::startInternal(Callable & callable,
            Callable::Callback callback,
            uint64_t timeout, uint64_t repeat) 
        {
            assert(nullptr != _impl);

            VERIFY_UV(::uv_timer_start(&_impl->_uv, 
                &Impl::uv_timer_cb, 
                timeout, repeat));
            _impl->_callback = std::make_unique<Impl::tCallback>(callable);
            _impl->_callback->_callback = callback;
        }

        Async::Async() 
            : _impl(std::make_unique<Impl>())
        {
            _impl->_self = this;
        }

        Async::~Async() 
        {}

        void Async::send(void) 
        {
            assert(nullptr != _impl);

            VERIFY_UV(::uv_async_send(&_impl->_uv));
        }

        Async::Impl * Async::impl(void) const 
        {
            return _impl.get();
        }

        void Async::initInternal(Loop & loop, Callable & callable,
            Callable::Callback callback_) 
        {
            assert(nullptr != _impl);
            assert(nullptr != loop.impl());
            _impl->_callback = std::make_unique<Impl::tCallback>(callable);
            _impl->_callback->_callback = callback_;
            VERIFY_UV(::uv_async_init(&loop.impl()->_uv, 
                &_impl->_uv, &Impl::uv_async_cb));
            _impl->_uv.data = reinterpret_cast<decltype(_impl->_uv.data)>(_impl.get());
        }

        void Async::close(void) 
        {
            auto impl_ = _impl.release();
            if (nullptr != impl_) {
                impl_->_self = nullptr;
                ::uv_close(reinterpret_cast<::uv_handle_t*>(&impl_->_uv),
                    &Impl::uv_close_cb);
            }
        }

        Tcp::Connect::Connect() 
            : _impl(std::make_unique<Impl>())
        {}

        Tcp::Connect::Connect(Connect && other) 
            : _impl(std::move(other._impl))
        {}

        Tcp::Connect& Tcp::Connect::operator= (Connect && other) 
        {
            _impl = std::move(other._impl);
            return *this;
        }

        Tcp::Connect::~Connect()
        {}

        uint64_t Tcp::Connect::tag() const
        {
            return reinterpret_cast<uint64_t>(_impl.get());
        }

        const Tcp::Endpoint & Tcp::Connect::server(void) const 
        {
            assert(nullptr != _impl);
            assert(nullptr != _impl->_endpoint);
            return *_impl->_endpoint;
        }
        // ��֧�� [1/27/2021 brian.wang]
//         void Tcp::Connect::cancel(void) 
//         {
//             assert(nullptr != _impl);
//             VERIFY_UV(::uv_cancel(reinterpret_cast<::uv_req_t*>(&_impl->_connect)));
//         }

        Tcp::Connect::Impl * Tcp::Connect::impl()const 
        {
            return _impl.get();
        }

        Tcp::Connect::Connect(std::shared_ptr<Impl> impl_) 
            : _impl(std::move(impl_))
        {}


        Tcp::ConnectRef::ConnectRef() 
            : _impl()
        {}

        Tcp::ConnectRef::ConnectRef(const Connect & connect_) 
            : _impl(connect_._impl)
        {}

        Tcp::ConnectRef::~ConnectRef() 
        {}

        Tcp::Connect Tcp::ConnectRef::retain()
        {
            return Tcp::Connect(_impl.lock());
        }

        Tcp::ConnectRef::ConnectRef(const ConnectRef & other) 
            : _impl(other._impl)
        {}

        Tcp::ConnectRef& Tcp::ConnectRef::operator= (const ConnectRef & other)
        {
            _impl = std::move(other._impl);
            return *this;
        }

        Tcp::ConnectRef::ConnectRef(ConnectRef && other) 
            : _impl(std::move(other._impl))
        {
        }

        Tcp::ConnectRef& Tcp::ConnectRef::operator= (ConnectRef && other) 
        {
            _impl = std::move(other._impl);
            return *this;
        }

        Tcp::ConnectRef::ConnectRef(std::weak_ptr<Connect::Impl> impl_) 
            : _impl(impl_)
        {}

        Tcp::Write::Write() 
            : _impl(std::make_unique<Impl>())
        {}

        Tcp::Write::Write(Write && other) 
            : _impl(std::move(other._impl))
        {}

        Tcp::Write& Tcp::Write::operator= (Write && other) 
        {
            _impl = std::move(other._impl);
            return *this;
        }

        Tcp::Write::~Write() 
        {}

        uint64_t Tcp::Write::tag() const
        {
            return reinterpret_cast<uint64_t>(_impl.get());
        }

        void Tcp::Write::addData(Buffer buf) 
        {
            assert(nullptr != _impl);
            assert(nullptr != buf.impl());
            assert(buf.impl()->size() > 0);

            _impl->_bufs.push_back(buf.impl()->buffer());
        }

        Tcp::Write::Impl * Tcp::Write::impl() const
        {
            return _impl.get();
        }

        Tcp::Write::Write(std::unique_ptr<Impl> impl_) 
            : _impl(std::move(impl_))
        {}

        Tcp::Tcp() 
            : _impl(std::make_unique<Impl>(this))
        {}

        Tcp::~Tcp() 
        {}

        void Tcp::init(Loop & loop,
            uint32_t flags)
        {
            _impl->_uv.data = reinterpret_cast<void*>(this);
            VERIFY_UV(::uv_tcp_init_ex(&loop.impl()->_uv, 
                &_impl->_uv, flags));
        }

        void Tcp::close(void) 
        {
            auto impl_ = _impl.release();
            if (nullptr != impl_) {
                impl_->_uv.data = nullptr;
                ::uv_close(reinterpret_cast<::uv_handle_t*>(&impl_->_uv), 
                    &Impl::uv_close_cb);
            }
        }

        void Tcp::bind(const Endpoint & endpoint_, uint32_t flags)
        {
            assert(nullptr != _impl);

            VERIFY_UV(::uv_tcp_bind(&_impl->_uv, endpoint_.data(), flags));
        }

        void Tcp::connect(ConnectRef connect_, const Endpoint & endpoint_,
            Callable & callable, void(Callable::*connectCallback)(ConnectRef, int status)) 
        {
            assert(nullptr != _impl);

            auto c = connect_._impl.lock();
            assert(nullptr != c);
            c->_delegate = std::make_unique<Connect::Impl::Delegate>(callable);
            c->_delegate->_connectCallback = connectCallback;
            c->_endpoint = std::make_unique<Endpoint>(endpoint_);
            VERIFY_UV(::uv_tcp_connect(&c->_connect, &_impl->_uv,
                endpoint_.data(),
                &Connect::Impl::uv_connect_cb));
            c->_self = c;
        }

        void Tcp::accept(Tcp & client) 
        {
            assert(nullptr != _impl);
            assert(nullptr != client._impl);

            VERIFY_UV(::uv_accept(reinterpret_cast<::uv_stream_t*>(&_impl->_uv), 
                reinterpret_cast<::uv_stream_t*>(&client._impl->_uv)));
        }

        void Tcp::startRead(Callable & callable, void(Callable::*recvCallback)(const Buffer&, int error)) 
        {
            assert(nullptr != _impl);
            _impl->_delegate = std::make_unique<Impl::Delegate>(callable);
            _impl->_delegate->_recvCallback = recvCallback;
            VERIFY_UV(::uv_read_start(reinterpret_cast<::uv_stream_t*>(&_impl->_uv), 
                &Impl::uv_alloc_cb, &Impl::uv_read_cb));
        }

        void Tcp::stopRead() 
        {
            assert(nullptr != _impl);

            VERIFY_UV(::uv_read_stop(reinterpret_cast<::uv_stream_t*>(&_impl->_uv)));
        }

        bool Tcp::write(Write write, 
            Callable & callable, void(Callable::*writeCallback)(Write, int status))
        {
            assert(nullptr != _impl);
            auto w_ = write._impl.release();
            assert(nullptr != w_);
            assert(w_->_bufs.size() > 0);
            std::vector<::uv_buf_t> bufs;
            bufs.resize(w_->_bufs.size());
            int index = 0;
            for (auto & buf_ : w_->_bufs) {
                assert(buf_->_size > 0);
                bufs[index].base = buf_->_buf;
                bufs[index].len = static_cast<decltype(bufs[index].len)>(buf_->_size);
            }
            w_->_delegate = std::make_unique<Write::Impl::Delegate>(callable);
            w_->_delegate->_writeCallback = writeCallback;
            w_->_server = this;
            return (0 ==::uv_write(&w_->_write, reinterpret_cast<::uv_stream_t*>(&_impl->_uv),
                bufs.data(), static_cast<unsigned int>(bufs.size()), 
                &Write::Impl::uv_write_cb));
        }

        bool Tcp::write(Write write, Tcp & client,
            Callable & callable, void(Callable::*writeCallback)(Write, int status))
        {
            assert(nullptr != _impl);
            assert(nullptr != client._impl);
            auto w_ = write._impl.release();
            assert(nullptr != w_);
            assert(w_->_bufs.size() > 0);
            std::vector<::uv_buf_t> bufs;
            bufs.resize(w_->_bufs.size());
            int index = 0;
            for (auto & buf_ : w_->_bufs) {
                assert(buf_->_size > 0);
                bufs[index].base = buf_->_buf;
                bufs[index].len = static_cast<decltype(bufs[index].len)>(buf_->_size);
            }
            w_->_delegate = std::make_unique<Write::Impl::Delegate>(callable);
            w_->_delegate->_writeCallback = writeCallback;
            w_->_server = this;
            w_->_client = &client;
            return (0 == ::uv_write2(&w_->_write, reinterpret_cast<::uv_stream_t*>(&_impl->_uv),
                bufs.data(), static_cast<unsigned int>(bufs.size()),
                reinterpret_cast<::uv_stream_t*>(&client._impl->_uv), 
                &Write::Impl::uv_write_cb));
        }
    }
}