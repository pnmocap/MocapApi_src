#include "buffer_impl.h"
#include <cassert>
#include <cstring>
#if 0
#include <iostream>
#include <unordered_map>
class MemRecorder 
{
public:

    static MemRecorder & instance() 
    {
        static MemRecorder kMemRecorder;
        return kMemRecorder;
    }

    void * record(void * p, std::size_t size, const char * f, int l) 
    {
        _blocks.emplace(p, std::make_unique<ITEM>(p, size, f, l));
        return p;
    }

    void erase(void * p) 
    {
        auto iter = _blocks.find(p);
        if (iter != _blocks.end()) {
            _blocks.erase(iter);
        }
    }

private:
    MemRecorder() 
    {}

    ~MemRecorder() 
    {
        for (auto &block_ : _blocks) {
            std::cout << std::hex << reinterpret_cast<uint64_t>(block_.second->_ptr) << " "
                << std::dec << block_.second->_size << " "
                << block_.second->_file << " "
                << std::dec << block_.second->_line
                << std::endl;
        }
    }

    struct ITEM{
        ITEM(void * p, std::size_t size, const char * f, int l)
            : _ptr(p)
            , _size(size)
            , _file(f)
            , _line(l)
        {}

        void * _ptr;
        std::size_t _size;
        std::string _file;
        int _line;
    };
    std::unordered_map<void*, std::unique_ptr<ITEM>> _blocks;
};

void * operator new(std::size_t size, const char * f, int l) 
{
    return MemRecorder::instance()
        .record(operator new(size), size, f, l);
}

void operator delete(void*p, const char*, int l) 
{
    operator delete(p);
    MemRecorder::instance().erase(p);
}

#define new(s) new(s, __FILE__, __LINE__)
#define delete(p) delete(p, __FILE__, __LINE__)
#endif

namespace libdu {

    base::ref<buffer_t> buffer_t::create()
    {
        return createWithReserve(1);
    }

    void buffer_t::destroy(buffer_t * buf) 
    {
        operator delete(buf);
    }

    base::ref<buffer_t> buffer_t::createWithReserve(std::size_t size_)
    {
        assert(size_ > 0);

        base::ref<buffer_t> r(reinterpret_cast<buffer_t*>(operator new (sizeof(buffer_t) + size_ - 1)),
            [](buffer_t * buf) {
            buffer_t::destroy(buf);
        });
        r->_size = 0;
        r->_reserve = size_;
        return r;
    }

    base::ref<buffer_t> buffer_t::create(std::size_t size_)
    {
        assert(size_ > 0 );

        auto r = createWithReserve(size_);
        r->_size = size_;
        return r;
    }

    base::ref<buffer_t> buffer_t::create(const std::string & bytes)
    {
        assert(!bytes.empty());

        auto r = create(bytes.size());
        std::memcpy(r->_buf, bytes.data(), bytes.size());
        return r;
    }

    base::ref<buffer_t> buffer_t::clone(const buffer_t & src)
    {
        assert(src._size > 0);
        auto r = create(src._size);
        std::memcpy(r->_buf, src._buf, src._size);
        return r;
    }

    base::ref<buffer_t> buffer_t::resize(base::ref<buffer_t> src, std::size_t size_)
    {
        auto dst = src;
        if (src->_reserve < size_) {
            dst = reserve(src, size_);
        }
        dst->_size = size_;
        return dst;
    }

    base::ref<buffer_t> buffer_t::reserve(base::ref<buffer_t> src, std::size_t size_)
    {
        assert(src->_reserve < size_);
        auto dst = createWithReserve(size_);
        std::memcpy(dst->_buf, src->_buf, src->_size);
        dst->_size = src->_size;
        return dst;
    }

    base::ref<buffer_t> buffer_t::get(char * buf_, std::size_t size_)
    {
        buffer_t * r = reinterpret_cast<buffer_t *>( buf_ + 1 - sizeof(buffer_t));
        assert(r->_reserve >= size_);
        return base::ref<buffer_t>(r,
            [](buffer_t * r) {
            buffer_t::destroy(r);
        });
    }

    InternalBuffer::InternalBuffer() 
        : _mutableBuffer(buffer_t::create())
        , _mutable(false)
    {}

    InternalBuffer::InternalBuffer(std::size_t size_) 
        : _mutableBuffer(buffer_t::create(size_))
        , _mutable(false)
    {
        _mutableBuffer->_reserve = size_;
        _mutableBuffer->_size = size_;
    }

    InternalBuffer::InternalBuffer(const std::string & bytes_) 
        : _mutableBuffer(buffer_t::create(bytes_))
        , _mutable(false)
    {}

    InternalBuffer::InternalBuffer(base::ref<buffer_t> buf_)
        : _mutableBuffer(std::move(buf_))
        , _mutable(false)
    {}

    InternalBuffer::InternalBuffer(const InternalBuffer & other)
        : _mutableBuffer()
    {
        if (other._mutableBuffer) {
            _mutableBuffer = buffer_t::clone(*other._mutableBuffer);
        }
    }

    InternalBuffer::~InternalBuffer() 
    {}

    std::size_t InternalBuffer::offset_valid(std::size_t offset_) const 
    {
        assert(nullptr != _mutableBuffer);
        assert(_mutableBuffer->_size > offset_);

        return _mutableBuffer->_size - offset_;
    }

    void * InternalBuffer::offset_data(std::size_t offset_) const 
    {
        assert(nullptr != _mutableBuffer);

        return _mutableBuffer->_buf + offset_;
    }

    void InternalBuffer::resetMutable(void) 
    {
        _mutable = false;
    }

    void InternalBuffer::setMutable(void) 
    {
        _mutable = true;
    }

    bool InternalBuffer::isMutable() const 
    {
        return _mutable;
    }

    std::size_t InternalBuffer::size(void) const 
    {
        assert(nullptr != _mutableBuffer);

        return _mutableBuffer->_size;
    }

    void InternalBuffer::resize(std::size_t size_) 
    {
        assert(nullptr != _mutableBuffer);
        assert(_mutable);

        _mutableBuffer = buffer_t::resize(_mutableBuffer, size_);
    }

    void * InternalBuffer::appendBlock(std::size_t size_) 
    {
        assert(nullptr != _mutableBuffer);
        assert(_mutable);

        auto pos_ = _mutableBuffer->_size;
        _mutableBuffer = buffer_t::resize(_mutableBuffer, size_ + pos_);
        return _mutableBuffer->_buf + pos_;
    }

    void InternalBuffer::remove(std::size_t offset_, std::size_t size_) 
    {
        assert(nullptr != _mutableBuffer);
        if (offset_ + size_ == _mutableBuffer->_size) {
            _mutableBuffer->_size = 0;
        }
        else if (offset_ + size_ < _mutableBuffer->_size) {
            auto dst_ = _mutableBuffer->_buf + offset_;
            auto src_ = _mutableBuffer->_buf + offset_ + size_;
            _mutableBuffer->_size -= (offset_ + size_);
            std::memcpy(dst_, src_, _mutableBuffer->_size);
        }
        else {
            // error [7/15/2022 brian.wang]
            assert(false);
        }
    }

    char * InternalBuffer::data(void) const 
    {
        assert(nullptr != _mutableBuffer);

        return _mutableBuffer->_buf;
    }

    void InternalBuffer::reserve(std::size_t new_cap) 
    {
        assert(nullptr != _mutableBuffer);

        _mutableBuffer = buffer_t::reserve(_mutableBuffer, new_cap);
    }

    std::size_t InternalBuffer::capacity() const 
    {
        assert(nullptr != _mutableBuffer);

        return _mutableBuffer->_reserve;
    }

    base::ref<buffer_t> InternalBuffer::buffer() const
    {
        assert(nullptr != _mutableBuffer);

        return _mutableBuffer;
    }

    Buffer::Piece::Impl::Impl(std::shared_ptr<InternalBuffer> internalBuffer_,
        std::size_t offset_) 
        : _internalBuffer(internalBuffer_)
        , _offset(offset_)
    {}

    std::size_t Buffer::Piece::Impl::valid(void) const 
    {
        assert(nullptr != _internalBuffer);

        return _internalBuffer->offset_valid(_offset);
    }

    void * Buffer::Piece::Impl::data() const 
    {
        assert(nullptr != _internalBuffer);

        return _internalBuffer->offset_data(_offset);
    }

    void Buffer::Piece::Impl::copy(const void * data_,
        std::size_t size_) 
    {
        assert(nullptr != _internalBuffer);
        assert(_internalBuffer->offset_valid(_offset) >= size_);
        assert(_internalBuffer->isMutable());

        std::memcpy(_internalBuffer->offset_data(_offset), data_, size_);
    }

    std::unique_ptr<Buffer::Impl> Buffer::Piece::Impl::buffer() const 
    {
        assert(nullptr != _internalBuffer);
        assert(_internalBuffer->offset_valid(_offset) > 0);
        return std::make_unique<Buffer::Impl>(_internalBuffer, _offset);
    }

    Buffer::Impl::Impl() 
        : _internalBuffer(std::make_shared<InternalBuffer>())
        , _offset(0)
    {}

    Buffer::Impl::Impl(std::size_t size_) 
        : _internalBuffer(std::make_shared<InternalBuffer>(size_))
        , _offset(0)
    {}

    Buffer::Impl::Impl(const std::string & bytes_) 
        : _internalBuffer(std::make_shared<InternalBuffer>(std::move(bytes_)))
        , _offset(0)
    {}

    Buffer::Impl::Impl(base::ref<buffer_t> buf_)
        : _internalBuffer(std::make_shared<InternalBuffer>(std::move(buf_)))
        , _offset(0)
    {}

    Buffer::Impl::Impl(std::shared_ptr<InternalBuffer> internalBuffer,
        std::size_t offset_) 
        : _internalBuffer(internalBuffer)
        , _offset(offset_)
    {}

    Buffer::Impl::Impl(const Impl & other) 
        : _internalBuffer(other._internalBuffer)
        , _offset(other._offset)
    {
#if 0   // replace by needCloneInternalBuffer and cloneInternalBuffer [10/14/2020 brian.wang]
        if (other._internalBuffer) {
            _internalBuffer = std::make_shared<InternalBuffer>(*other._internalBuffer);
        }
#endif
    }

    std::unique_ptr<Buffer::Piece::Impl> Buffer::Impl::indexPiece(std::size_t index) 
    {
        assert(nullptr != _internalBuffer);
        assert(_internalBuffer->offset_valid(_offset + index) > 0);
        
        return std::make_unique<Piece::Impl>(_internalBuffer, _offset + index);
    }

    void Buffer::Impl::resetMutable(void) 
    {
        assert(nullptr != _internalBuffer);

        _internalBuffer->resetMutable();
    }

    void Buffer::Impl::setMutable(void) 
    {
        assert(nullptr != _internalBuffer);

        _internalBuffer->setMutable();
    }

    bool Buffer::Impl::isMutable() const 
    {
        assert(nullptr != _internalBuffer);

        return _internalBuffer->isMutable();
    }
    
    std::size_t Buffer::Impl::size(void) const 
    {
        assert(nullptr != _internalBuffer);

        return _internalBuffer->size() - _offset;
    }

    void Buffer::Impl::resize(std::size_t size_) 
    {
        assert(nullptr != _internalBuffer);
        assert(_offset == 0);

        _internalBuffer->resize(size_ + _offset);
    }

    void * Buffer::Impl::appendBlock(std::size_t size_) 
    {
        assert(nullptr != _internalBuffer);

        return _internalBuffer->appendBlock(size_);
    }

    void Buffer::Impl::copy(const void * data_,
        std::size_t size_) 
    {
        assert(nullptr != _internalBuffer);
        assert(_internalBuffer->size() >= size_);
        assert(_internalBuffer->isMutable());

        std::memcpy(_internalBuffer->data(), data_, size_);
    }

    void Buffer::Impl::reserve(std::size_t new_cap) 
    {
        assert(nullptr != _internalBuffer);
        assert(_internalBuffer->isMutable());
        assert(_offset == 0);

        _internalBuffer->reserve(new_cap + _offset);
    }

    void Buffer::Impl::removeLeft(std::size_t size_) 
    {
        assert(nullptr != _internalBuffer);
        assert(_internalBuffer->isMutable());
        assert(_offset == 0);

        _internalBuffer->remove(_offset, size_);
    }

    std::size_t Buffer::Impl::capacity() const 
    {
        assert(nullptr != _internalBuffer);
        
        return _internalBuffer->capacity() - _offset;
    }

    void * Buffer::Impl::data(void) 
    {
        assert(nullptr != _internalBuffer);

        return _internalBuffer->data() + _offset;
    }

    base::ref<buffer_t> Buffer::Impl::buffer() const
    {
        assert(nullptr != _internalBuffer);
        assert(_offset == 0);

        auto internalBuffer = std::move(_internalBuffer);
        return std::move(internalBuffer->buffer());
    }

    bool Buffer::Impl::needCloneInternalBuffer() const 
    {
        assert(nullptr != _internalBuffer);

        return _internalBuffer.use_count() > 1;
    }
    
}