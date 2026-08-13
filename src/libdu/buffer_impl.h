#pragma once
#include "libdu.h"
#include <base/ref.hpp>
#include <string>

namespace libdu {
    
#pragma pack(push)

#pragma pack(1)

    struct buffer_t{
        std::size_t _reserve;
        std::size_t _size;
        char _buf[1];

        static base::ref<buffer_t> create();

        static base::ref<buffer_t> createWithReserve(std::size_t size_);

        static base::ref<buffer_t> create(std::size_t size_);

        static base::ref<buffer_t> create(const std::string & bytes);

        static base::ref<buffer_t> clone(const buffer_t & src);

        static base::ref<buffer_t> resize(base::ref<buffer_t> src, std::size_t size_);

        static base::ref<buffer_t> reserve(base::ref<buffer_t> src, std::size_t size_);

        static base::ref<buffer_t> get(char * buf_, std::size_t size_);

    private:
        static void destroy(buffer_t * buf);

    };
#pragma pack(pop)

    struct InternalBuffer 
    {
        InternalBuffer();

        explicit InternalBuffer(std::size_t size_);

        explicit InternalBuffer(const std::string & bytes_);

        explicit InternalBuffer(base::ref<buffer_t> buf_);

        InternalBuffer(const InternalBuffer & );
                
        InternalBuffer& operator= (const InternalBuffer & other) = delete;
                
        InternalBuffer(InternalBuffer && other) = delete;
                
        InternalBuffer& operator= (InternalBuffer && other) = delete;

        ~InternalBuffer();

        std::size_t offset_valid(std::size_t offset_) const;

        void * offset_data(std::size_t offset_) const;

        void resetMutable(void);

        void setMutable(void);

        bool isMutable() const;

        std::size_t size(void) const;

        void resize(std::size_t size_);

        void * appendBlock(std::size_t size_);

        char * data(void) const;

        void reserve(std::size_t new_cap);

        void remove(std::size_t offset_, std::size_t size_);

        std::size_t capacity() const;

        base::ref<buffer_t> buffer() const;
        
    private:
        base::ref<buffer_t> _mutableBuffer;
        bool _mutable;
    };

    class Buffer::Piece::Impl 
    {
    public:
        Impl(std::shared_ptr<InternalBuffer> internalBuffer_,
            std::size_t offset_);

        std::size_t valid() const;

        void * data() const;

        void copy(const void * data_, 
            std::size_t size_);

        std::unique_ptr<Buffer::Impl> buffer() const;

        Impl(const Impl & other) = delete;
                
        Impl& operator= (const Impl & other) = delete;
                
        Impl(Impl && other) = delete;
                
        Impl& operator= (Impl && other) = delete;

        std::shared_ptr<InternalBuffer> _internalBuffer;
        std::size_t _offset;
    };

    class Buffer::Impl 
    {
    public:
        Impl();

        explicit Impl(std::size_t size_);

        explicit Impl(const std::string & bytes_);

        explicit Impl(base::ref<buffer_t> buf_);

        Impl(std::shared_ptr<InternalBuffer> internalBuffer, 
            std::size_t offset_);

        Impl(const Impl & other);
                
        Impl& operator= (const Impl & other) = delete;
                
        Impl(Impl && other) = delete;
                
        Impl& operator= (Impl && other) = delete;

        std::unique_ptr<Buffer::Piece::Impl> indexPiece(std::size_t index);

        void resetMutable(void);

        void setMutable(void);

        bool isMutable() const;

        std::size_t size(void) const;

        void resize(std::size_t size_);

        void * appendBlock(std::size_t size_);

        void copy(const void * data_, 
            std::size_t size_);

        void reserve(std::size_t new_cap);

        void removeLeft(std::size_t size_);

        std::size_t capacity() const;

        void * data(void);

        base::ref<buffer_t> buffer() const;

        bool needCloneInternalBuffer() const;

        void cloneInternalBuffer(void);

    private:
        std::shared_ptr<InternalBuffer> _internalBuffer;
        std::size_t _offset;
    };

    
}