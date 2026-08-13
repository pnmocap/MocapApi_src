#pragma once
#include <cstdint>
#include <cstddef>
#include <cassert>
#include <list>
#include <limits>
#include "libdu.h"

namespace libdu {
    namespace protocol {

#pragma pack(push)
#pragma pack(1)
        struct SHORT_HEART_BIT
        {
            uint8_t _flags;
            uint8_t _sequenceNumber;
            uint8_t _type;
        };
#pragma pack(pop)

        enum HeaderFlags
        {
            eServerFlag = 0x10,
            eCID1Byte   = 0x20, // size of connection id [9/15/2020 brian.wang]
            eCID4Bytes  = 0x40, // size of connection id [9/15/2020 brian.wang]
            eCID8Bytes  = 0x60, // size of connection id [9/15/2020 brian.wang]
            eReset      = 0x80,
            eFNB2Bytes   = 0x01, // size of frame number [9/15/2020 brian.wang]
            eFNB4Bytes  = 0x02, // size of frame number [9/15/2020 brian.wang]
            eFNB6Bytes  = 0x03, // size of frame number [9/15/2020 brian.wang]
            eFT2Byte    = 0x04, // size of frame type [9/25/2020 brian.wang]
        };

        // data packet flags [10/29/2020 brian.wang]
        enum {
            ePartialBegin   = 0x80,
            ePartialEnd     = 0x01,
            eLPID1Bytes      = 0x02, // 1 byte for large packet flag [10/30/2020 brian.wang]
            eLPID2Bytes      = 0x04, // 2 bytes for large packet id [10/30/2020 brian.wang]
        };

        enum {
            kMinMtu = 1280,
            kMaxDataHeader = 1 /* flags */+ 6 /* length of max frame number */ + 1 /*'D'*/ + 1/*data message flags*/,
        };

        class PacketBuilder
        {
        public:

            PacketBuilder();

            ~PacketBuilder();

            PacketBuilder & setFrameNumber(uint64_t fnStart);

            template<typename PacketTag>
            PacketBuilder & setPacketTag(PacketTag tag)
            {
                setPacketTag(&tag, sizeof(PacketTag));
                return *this;
            }

            PacketBuilder & setOffset(std::size_t offset_) 
            {
                _offset = offset_;
                return *this;
            }

            std::size_t offset(void) const 
            {
                return _offset;
            }

            PacketBuilder & resetOffset(void) 
            {
                _offset = 0;
                return *this;
            }

            int largePacketId(void) const 
            {
                return _largePacketId;
            }

            void setLargePacketId(int largePacketId_)
            {
                _largePacketId = largePacketId_;
            }

            PacketBuilder & setPartial(void) 
            {
                _isPartial = true;
                return *this;
            }

            bool isPartial(void) const 
            {
                return _isPartial;
            }

            PacketBuilder & resetPartial(void) 
            {
                _isPartial = false;
                return *this;
            }

            uint8_t packetFlags(void) const
            {
                return _packetFlags;
            }

            std::size_t packetTagOffset(void) const
            {
                return _packetTagOffset;
            }

            std::size_t contentOffset(void) const
            {
                return _contentOffset;
            }

            MutableBuffer build(const void * data, std::size_t size, std::size_t reserveSize) const;

            PacketBuilder(const PacketBuilder & other) = delete;

            PacketBuilder& operator= (const PacketBuilder & other) = delete;

            PacketBuilder(PacketBuilder && other) = delete;

            PacketBuilder& operator= (PacketBuilder && other) = delete;

        private:
            uint8_t _packetFlags;
            uint32_t _packetTag;
            uint64_t _frameNumber;
            std::size_t _packetTagOffset;
            std::size_t _contentOffset;
            std::size_t _packetTagSize;
            std::size_t _frameNumberSize;
            bool _isPartial;
            std::size_t _offset;
            int _largePacketId;

            void setPacketTag(const void * data, std::size_t size_);

        };

        class PacketAssembly 
        {
        public:

            PacketAssembly();

            ~PacketAssembly();

            bool operator()(const Buffer & buffer);

            Buffer fetch();

            PacketAssembly(const PacketAssembly & other) = delete;
                    
            PacketAssembly& operator= (const PacketAssembly & other) = delete;
                    
            PacketAssembly(PacketAssembly && other) = delete;
                    
            PacketAssembly& operator= (PacketAssembly && other) = delete;

        private:
            std::list<Buffer> _buffers;
            std::list<Buffer> _partialBuffers;
            int _lastLargePacketId;
        };

        template<typename EnumType >
        bool test_byte_flag(uint8_t flags, EnumType flag)
        {
            return ((flags & flag) == flag);
        }

        enum ConnectionFlags {
            eInfoString =   0x01,
            eVersionNum =   0x02
        };

        template<typename FNSize>
        std::size_t calc_packet_size(uint64_t connectionId_, uint32_t version, std::size_t data_size) 
        {
            return sizeof(uint8_t) + sizeof(connectionId_) + sizeof(version) + data_size + sizeof(FNSize);
        }

        MutableBuffer create_unversal_data_packet(uint64_t frameNumber,
            const void * data, size_t size);

        Buffer get_data_from_unversal_packet(const Buffer & buf);

        MutableBuffer create_unversal_data_part_packet(PacketBuilder & builder,
            const void * data, size_t size);

        Buffer get_frame_buffer(Buffer buf);

        PacketBuilder & set_data_packet_header(PacketBuilder & builder);

        template<typename GNFun>
        std::vector<MutableBuffer> create_unversal_data_packets(const GNFun & funGn, 
            const void * data, size_t size) 
        {
            PacketBuilder builder;
            
            set_data_packet_header(builder);
            builder.resetPartial();
            std::vector<MutableBuffer> bufs;
            bufs.reserve(size / kMinMtu + 1);
            for (size_t offset =0; offset < size; ){
                builder.setFrameNumber(funGn());
                builder.resetOffset();
                bufs.emplace_back(create_unversal_data_part_packet(builder,
                    reinterpret_cast<const char*>(data) + offset,
                    size - offset));
                offset += builder.offset();
            }
            return std::move(bufs);
        }

        template<typename tBuffer>
        MutableBuffer get_data_from_part_unversal_packets(const std::vector<tBuffer> & bufs) 
        {
            MutableBuffer r;
            for (auto & buf : bufs){
                auto data = get_data_from_unversal_packet(buf);
                r.append(data);
            }
            return std::move(r);
        }

        MutableBuffer create_heartbit_packet(uint64_t frameNumber);

        template<typename Buffer>
        std::size_t get_packet_frame_number_size(const Buffer & buf) 
        {
            std::size_t rs = 1;
            auto flags = static_cast<uint8_t>(buf[0]);
            switch (flags & eFNB6Bytes)
            {
            case eFNB2Bytes:
                rs = 2;
                break;
            case eFNB4Bytes:
                rs = 4;
                break;
            case eFNB6Bytes:
                rs = 6;
                break;
            default:
                break;
            }
            return rs;
        }

        template<typename Buffer>
        std::size_t get_packet_frme_tag_size(const Buffer & buf) 
        {
            return test_byte_flag(buf[0], eFT2Byte) ? 2 : 1;
        }

        template<typename Buffer>
        uint16_t get_packet_frme_tag(const Buffer & buf) 
        {
            auto offset = 1 + // flags mask  [10/12/2020 brian.wang]
                get_packet_frame_number_size(buf);
            return test_byte_flag(buf[0], eFT2Byte) ? static_cast<uint16_t>(buf[offset]) : static_cast<uint8_t>(buf[offset]);
        }

        template<typename TagType>
        MutableBuffer create_packet(TagType tag, uint64_t frameNumber, std::size_t reserved)
        {
            static_assert(sizeof(TagType) == 1 || sizeof(TagType) == 2);

            std::size_t totalReserved = 1 + // 帧头标记 [10/11/2020 brian.wang]
                sizeof(TagType) + // 普通数据包帧类型标记只有一个字节 [10/11/2020 brian.wang]
                reserved;
            MutableBuffer buf;
            uint8_t flags = 0;

            if (sizeof(TagType) == 2) {
                flags |= eFT2Byte;
            }
            if (frameNumber > (std::numeric_limits<uint32_t>::max)()) {
                flags |= eFNB6Bytes;
                totalReserved += 6;
                buf.reserve(totalReserved);
                buf.append(flags);
                buf.append(&frameNumber, 6);
            }
            else if (frameNumber > (std::numeric_limits<uint16_t>::max)()) {
                flags |= eFNB4Bytes;
                totalReserved += 4;
                buf.reserve(totalReserved);
                buf.append(flags);
                buf.append(&frameNumber, 4);
            }
            else if (frameNumber > (std::numeric_limits<uint8_t>::max)()) {
                flags |= eFNB2Bytes;
                totalReserved += 2;
                buf.reserve(totalReserved);
                buf.append(flags);
                buf.append(&frameNumber, 2);
            }
            else {
                totalReserved += 1;
                buf.reserve(totalReserved);
                buf.append(flags);
                buf.append(&frameNumber, 1);
            }
            buf.append(static_cast<TagType>(tag));
            return std::move(buf);
        }
    }
}