#include "libdu.h"
#include "client_impl.h"
#include "client_ref_impl.h"
#include "server_impl.h"
#include "buffer_impl.h"
#include <cassert>

namespace libdu {

    Buffer::Piece::Piece(std::unique_ptr<Impl> impl_) 
        : _impl(std::move(impl_))
    {}

    void * Buffer::Piece::data(std::size_t size_) 
    {
        assert(nullptr != _impl);
        auto valid_ = _impl->valid();
        assert(_impl->valid() >= size_);

        return _impl->data();
    }

    const void * Buffer::Piece::data(std::size_t size_) const 
    {
        assert(nullptr != _impl);
        assert(_impl->valid() >= size_);

        return _impl->data();
    }

    void Buffer::Piece::copy(const void * data_,
        std::size_t size_) 
    {
        assert(nullptr != _impl);

        return _impl->copy(data_, size_);
    }

    void Buffer::Piece::copyTo(void * buf, std::size_t size_) const 
    {
        ::memcpy(buf, data(size_), size_);
    }

    std::size_t Buffer::Piece::size(void) const 
    {
        assert(nullptr != _impl);

        return _impl->valid();
    }

    Buffer::Piece::operator Buffer ()const 
    {
        assert(nullptr != _impl);

        return Buffer(_impl->buffer());
    }

    Buffer::Piece::Impl * Buffer::Piece::impl(void) const 
    {
        return _impl.get();
    }

    Buffer::Piece::~Piece() 
    {}

    Buffer::Buffer()
        : _impl()
    {}

    Buffer::Buffer(std::unique_ptr<Impl> impl_) 
        : _impl(std::move(impl_))
    {}

    Buffer::Buffer(const std::string & bytes) 
        : _impl(std::make_unique<Impl>(std::move(bytes)))
    {}

    Buffer::Buffer(MutableBuffer buffer) 
        : _impl(std::move(buffer._impl))
    {
        if (_impl) {
            _impl->resetMutable();
        }
    }

    Buffer::Buffer(const Buffer & other) 
        : _impl()
    {
        if (other._impl) {
            _impl = std::make_unique<Impl>(*other._impl);
        }
    }

    Buffer& Buffer::operator= (const Buffer & other) 
    {
        if (other._impl) {
            _impl = std::make_unique<Impl>(*other._impl);
        }
        return *this;
    }

    Buffer::Buffer(Buffer && other) 
        : _impl(std::move(other._impl))
    {
        if (nullptr != _impl){
            if (_impl->isMutable()) {
                _impl->resetMutable();
            }
        }
    }

    Buffer& Buffer::operator= (Buffer && other) 
    {
        _impl = std::move(other._impl);
        return *this;
    }

    const void* Buffer::data(std::size_t size_) const
    {
        assert(nullptr != _impl);
        assert((size_ > 0) ? (_impl->size() >= size_) : true);

        return _impl->data();
    }

    std::size_t Buffer::size(void) const
    {
        assert(nullptr != _impl);

        return _impl->size();
    }

    const Buffer::Piece Buffer::operator[](std::size_t index) const
    {
        assert(nullptr != _impl);

        return Buffer::Piece(_impl->indexPiece(index));
    }

    void Buffer::copyTo(void * buf, std::size_t size_) const 
    {
        assert(nullptr != _impl);
        assert(_impl->size() >= size_);

        ::memcpy(buf, _impl->data(), size_);
    }

    Buffer::operator bool() const 
    {
        return nullptr != _impl;
    }

    bool Buffer::operator !()const 
    {
        return nullptr == _impl;
    }

    bool Buffer::equal(const void * buf, std::size_t size) const 
    {
        assert(nullptr != _impl);
        assert(size == _impl->size());

        return 0 == ::memcmp(_impl->data(), buf, size);
    }

    Buffer::Impl * Buffer::impl() const
    {
        return _impl.get();
    }

    Buffer::~Buffer() 
    {}

    MutableBuffer::MutableBuffer() 
        : Buffer(std::make_unique<Impl>())
    {
        _impl->setMutable();
    }
    
    MutableBuffer::MutableBuffer(std::size_t size_) 
        : Buffer(std::make_unique<Impl>(size_))
    {
        _impl->setMutable();
    }

    MutableBuffer::MutableBuffer(const MutableBuffer & other) 
        : Buffer(static_cast<const Buffer&>(other))
    {
        _impl->setMutable();
    }

    MutableBuffer& MutableBuffer::operator= (const MutableBuffer & other) 
    {
        *static_cast<Buffer*>(this) = other;
        return *this;
    }

    MutableBuffer::MutableBuffer(MutableBuffer && other) 
        : Buffer(std::move(static_cast<Buffer&&>(other)))
    {
        if (nullptr != _impl) {
            if (!_impl->isMutable()) {
                _impl->setMutable();
            }
        }
    }

    MutableBuffer& MutableBuffer::operator= (MutableBuffer && other) 
    {
        *static_cast<Buffer*>(this) = std::move(other);
        return *this;
    }

    MutableBuffer::Piece MutableBuffer::operator[](std::size_t index) 
    {
        assert(nullptr != _impl);
        assert(_impl->isMutable());
        assert(!_impl->needCloneInternalBuffer());

        return MutableBuffer::Piece(_impl->indexPiece(index));
    }

    const MutableBuffer::Piece MutableBuffer::operator[](std::size_t index) const 
    {
        assert(nullptr != _impl);
        assert(_impl->isMutable());

        return MutableBuffer::Piece(_impl->indexPiece(index));
    }

    MutableBuffer::~MutableBuffer() 
    {}

    MutableBuffer & MutableBuffer::resize(std::size_t size_)
    {
        assert(nullptr != _impl);
        assert(_impl->isMutable());
        assert(!_impl->needCloneInternalBuffer());

        _impl->resize(size_);
        return *this;
    }

    MutableBuffer & MutableBuffer::copy(const void * data_,
        std::size_t size_) 
    {
        assert(nullptr != _impl);
        assert(_impl->isMutable());
        assert(!_impl->needCloneInternalBuffer());

        _impl->copy(data_, size_);
        return *this;
    }

    MutableBuffer & MutableBuffer::append(const void * data_,
        std::size_t size_) 
    {
        assert(nullptr != _impl);
        assert(_impl->isMutable());
        assert(!_impl->needCloneInternalBuffer());

        ::memcpy(_impl->appendBlock(size_), data_, size_);

        return *this;
    }

    MutableBuffer & MutableBuffer::append(const Buffer & buf)
    {
        assert(nullptr != _impl);
        assert(nullptr != buf.impl());
        assert(_impl->isMutable());
        assert(!_impl->needCloneInternalBuffer());

        ::memcpy(_impl->appendBlock(buf.impl()->size()), 
            buf.impl()->data(), buf.impl()->size());
        return *this;
    }

    void * MutableBuffer::appendBlock(std::size_t size_) 
    {
        assert(nullptr != _impl);
        assert(_impl->isMutable());
        assert(!_impl->needCloneInternalBuffer());

        return _impl->appendBlock(size_);
    }

    MutableBuffer & MutableBuffer::reserve(std::size_t new_cap)
    {
        assert(nullptr != _impl);

        assert(!_impl->needCloneInternalBuffer());
        _impl->reserve(new_cap);

        return *this;
    }

    MutableBuffer& MutableBuffer::removeLeft(std::size_t size_) 
    {
        assert(nullptr != _impl);

        assert(!_impl->needCloneInternalBuffer());
        _impl->removeLeft(size_);
        return *this;

    }

    std::size_t MutableBuffer::capacity() const 
    {
        assert(nullptr != _impl);
        return _impl->capacity();
    }

    void* MutableBuffer::data() const 
    {
        assert(nullptr != _impl);

        return _impl->data();
    }

    ClientRef::ClientRef() 
        : _impl()
    {}

    ClientRef::~ClientRef() 
    {}

    ClientRef::ClientRef(const ClientRef & other) 
        : _impl(other._impl)
    {
    }

    ClientRef& ClientRef::operator= (const ClientRef & other) 
    {
        if (nullptr != other.impl()) {
            _impl = other._impl;
        }
        else {
            _impl = nullptr;
        }
        return *this;
    }

    ClientRef::ClientRef(ClientRef && other) 
        : _impl(std::move(other._impl))
    {}

    ClientRef& ClientRef::operator= (ClientRef && other) 
    {
        _impl = std::move(other._impl);
        return *this;
    }

    ClientRef::operator bool() const 
    {
        return nullptr != _impl;
    }

    bool ClientRef::operator !() const 
    {
        return nullptr == _impl;
    }

    const IP_V4_ADDRESS_STRING & ClientRef::address(void) const 
    {
        assert(nullptr != _impl);

        return _impl->_address;
    }

    uint16_t ClientRef::port() const 
    {
        assert(nullptr != _impl);

        return _impl->_port;
    }

    const std::string & ClientRef::info() const 
    {
        assert(nullptr != _impl);

        return _impl->info();
    }

    bool ClientRef::operator ==(const ClientRef & other) const 
    {
        return tag() == other.tag();
    }

    std::size_t ClientRef::tag(void) const 
    {
        return reinterpret_cast<std::size_t>(_impl.get());
    }

    ClientRef::Impl * ClientRef::impl() const 
    {
        return _impl.get();
    }

    ClientRef::ClientRef(std::shared_ptr<Impl> impl_) 
        : _impl(std::move(impl_))
    {}

    Server::AsyncObserver::AsyncObserver() 
        : _impl(std::make_unique<Impl>())
    {}

    Server::AsyncObserver::~AsyncObserver() 
    {}

    void Server::AsyncObserver::setClientConnectedCallback(ClientConnectedCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_clientConnectedCallback = std::move(callback);
    }

    const Server::AsyncObserver::ClientConnectedCallback & Server::AsyncObserver::clientConnectedCallback(void) const
    {
        assert(nullptr != _impl);

        return _impl->_clientConnectedCallback;
    }

    void Server::AsyncObserver::setClientDisconnectedCallback(ClientDisconnectedCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_clientDisconnectedCallback = std::move(callback);
    }

    const Server::AsyncObserver::ClientDisconnectedCallback & Server::AsyncObserver::clientDisconnectedCallback(void) const 
    {
        assert(nullptr != _impl);

        return _impl->_clientDisconnectedCallback;
    }

    void Server::AsyncObserver::setClientLostCallback(ClientLostCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_clientLostCallback = std::move(callback);
    }

    const Server::AsyncObserver::ClientDisconnectedCallback & Server::AsyncObserver::clientLostCallback(void) const 
    {
        assert(nullptr != _impl);

        return _impl->_clientLostCallback;
    }

    void Server::AsyncObserver::setErrorOccurredCallback(ErrorOccurredCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_errorOccurredCallback = std::move(callback);
    }

    const Server::AsyncObserver::ErrorOccurredCallback & Server::AsyncObserver::errorOccurredCallback(void) const 
    {
        assert(nullptr != _impl);

        return _impl->_errorOccurredCallback;
    }

    void Server::AsyncObserver::setMessageArrivedCallback(MessageArrivedCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_messageArrivedCallback = std::move(callback);
    }

    const Server::AsyncObserver::MessageArrivedCallback & Server::AsyncObserver::messageArrivedCallback(void) const
    {
        assert(nullptr != _impl);

        return _impl->_messageArrivedCallback;
    }

    Server::AsyncObserver::AsyncObserver(const AsyncObserver & other) 
        : _impl(std::make_unique<Impl>(*other._impl))
    {}

    Server::AsyncObserver& Server::AsyncObserver::operator= (const AsyncObserver & other) 
    {
        _impl = std::make_unique<Impl>(*other._impl);
        return *this;
    }

    Server::AsyncObserver::AsyncObserver(AsyncObserver && other) 
        : _impl(std::move(other._impl))
    {}

    Server::AsyncObserver& Server::AsyncObserver::operator= (AsyncObserver && other) 
    {
        _impl = std::move(other._impl);
        return *this;
    }

    Server::AsyncObserver::Impl * Server::AsyncObserver::impl() const 
    {
        return _impl.get();
    }
    
    Server::Server() 
        : _impl(std::make_unique<Impl>())
    {}

    Server::~Server() 
    {
        if (_impl->_isOpened) {
            _impl->close();
        }
    }

    void Server::setObserver(AsyncObserver observer_) 
    {
        assert(nullptr != _impl);

        _impl->_observer = std::move(observer_);
    }

    const Server::AsyncObserver & Server::observer(void) const
    {
        assert(nullptr != _impl);

        return _impl->_observer;
    }

    void Server::open(const SERVER_CONNECT_PARAMS & connect_params,
        AsyncObserver observer_) 
    {
        assert(nullptr != _impl);
        assert(!_impl->_isOpened);

        _impl->_observer = std::move(observer_);
        _impl->open(connect_params);
    }

    void Server::open(const SERVER_CONNECT_PARAMS & connect_params)
    {
        assert(nullptr != _impl);
        assert(!_impl->_isOpened);

        _impl->open(connect_params);
    }

    void Server::close() 
    {
        assert(nullptr != _impl);

        _impl->checkAndWaitInitFinish();
        _impl->close();
    }

    void Server::send(Buffer buffer) 
    {
        assert(nullptr != _impl);

        _impl->checkAndWaitInitFinish();
        _impl->send(std::move(buffer));
    }

    void Server::send(Buffer buffer, ClientRef client_) 
    {
        assert(nullptr != _impl);
        assert(client_);

        _impl->checkAndWaitInitFinish();
        _impl->send(std::move(buffer), 
            client_.impl()->remoteClient());
    }

    std::vector<ClientRef> Server::clients() 
    {
        assert(nullptr != _impl);
        
        return _impl->clients();
    }

    void Server::setInfo(const char * info_, std::size_t size_) 
    {
        assert(nullptr != info_);
        assert(size_ > 0);
        assert(nullptr != _impl);

        _impl->checkAndWaitInitFinish();
        _impl->setInfo(std::string(info_, size_));
    }

    Server::Impl * Server::impl() const 
    {
        return _impl.get();
    }

    

    Client::AsyncObserver::AsyncObserver() 
        : _impl(std::make_unique<Impl>())
    {
    }

    Client::AsyncObserver::~AsyncObserver() 
    {}

    void Client::AsyncObserver::setConnectedServerCallback(ConnectedServerCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_connectedServerCallback = std::move(callback);
    }

    const Client::AsyncObserver::ConnectedServerCallback & Client::AsyncObserver::connectedServerCallback(void) const 
    {
        assert(nullptr != _impl);

        return _impl->_connectedServerCallback;
    }


    void Client::AsyncObserver::setServerLostCallback(ServerLostCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_serverLostCallback = std::move(callback);
    }

    const Client::AsyncObserver::ServerLostCallback & Client::AsyncObserver::serverLostCallback(void) const 
    {
        assert(nullptr != _impl);

        return _impl->_serverLostCallback;
    }

    void Client::AsyncObserver::setServerDisconnectedCallback(ServerDisconnectedCallback callback)
    {
        assert(nullptr != _impl);

        _impl->_serverDisconnectedCallback = std::move(callback);
    }

    const Client::AsyncObserver::ServerDisconnectedCallback & Client::AsyncObserver::serverDisconnectedCallback(void) const 
    {
        assert(nullptr != _impl);

        return _impl->_serverDisconnectedCallback;
    }

    void Client::AsyncObserver::setErrorOccurredCallback(ErrorOccurredCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_errorOccurredCallback = std::move(callback);
    }

    const Client::AsyncObserver::ErrorOccurredCallback & Client::AsyncObserver::errorOccurredCallback(void) const 
    {
        assert(nullptr != _impl);

        return _impl->_errorOccurredCallback;
    }

    void Client::AsyncObserver::setMessageArriveCallback(MessageArriveCallback callback) 
    {
        assert(nullptr != _impl);

        _impl->_messageArriveCallback = std::move(callback);
    }

    const Client::AsyncObserver::MessageArriveCallback & Client::AsyncObserver::messageArriveCallback(void) const
    {
        assert(nullptr != _impl);

        return _impl->_messageArriveCallback;
    }

    Client::AsyncObserver::AsyncObserver(const AsyncObserver & other) 
        : _impl(std::make_unique<Impl>(*other._impl))
    {}

    Client::AsyncObserver& Client::AsyncObserver::operator= (const AsyncObserver & other)
    {
        _impl = std::make_unique<Impl>(*other._impl);
        return *this;
    }

    Client::AsyncObserver::AsyncObserver(AsyncObserver && other) 
        : _impl(std::move(other._impl))
    {}

    Client::AsyncObserver& Client::AsyncObserver::operator= (AsyncObserver && other)
    {
        _impl = std::move(other._impl);
        return *this;
    }

    Client::AsyncObserver::Impl * Client::AsyncObserver::impl() const 
    {
        return _impl.get();
    }

    Client::Client() 
        : _impl(std::make_unique<Impl>())
    {}

    Client::~Client() 
    {
        if (_impl->_isOpened) {
            _impl->close();
        }
    }

    void Client::setObserver(AsyncObserver observer_) 
    {
        assert(nullptr != _impl);

        _impl->_observer = std::move(observer_);
    }

    const Client::AsyncObserver & Client::observer(void) const
    {
        assert(nullptr != _impl);

        return _impl->_observer;
    }

    void Client::open(const CLIENT_CONNECT_PARAMS & connect_params,
        AsyncObserver observer_) 
    {
        assert(nullptr != _impl);
        assert(!_impl->_isOpened);

        _impl->_observer = std::move(observer_);
        _impl->open(connect_params);
    }

    void Client::open(const CLIENT_CONNECT_PARAMS & connect_params) 
    {
        assert(nullptr != _impl);
        assert(!_impl->_isOpened);

        _impl->open(connect_params);
    }

    void Client::close() 
    {
        assert(nullptr != _impl);
        assert(_impl->_isOpened);

        _impl->checkAndWaitInitFinish();
        _impl->close();
    }

    void Client::setInfo(const char * info_, std::size_t size_) 
    {
        assert(nullptr != info_);
        assert(size_ > 0);
        assert(nullptr != _impl);

        _impl->checkAndWaitInitFinish();
        _impl->setInfo(std::string(info_, size_));
    }

    void Client::send(Buffer buffer)
    {
        assert(nullptr != _impl);

        _impl->checkAndWaitInitFinish();
        _impl->send(std::move(buffer));
    }

    Client::Impl * Client::impl() const 
    {
        return _impl.get();
    }
}
