#include "packet.h"
#include <cassert>
#include <random>

namespace libdu {
    namespace protocol {

        namespace {
            std::random_device kRandomDevice;  // 将用于为随机数引擎获得种子
            std::mt19937 kRandomEngine(kRandomDevice()); // 以播种标准 mersenne_twister_engine
            std::uniform_int_distribution<int> kLPIDGenerator(0, 255);
        }

        MutableBuffer create_unversal_data_packet(uint64_t frameNumber,
            const void * data, size_t size)
        {
            auto buf = create_packet('D', frameNumber, size + 1);
            buf.append(uint8_t(0));
            buf.append(data, size);
            assert(buf.size() + size < kMinMtu);
            return std::move(buf);
        }

        MutableBuffer create_heartbit_packet(uint64_t frameNumber) 
        {
            auto buf = create_packet('H', frameNumber, 0);
            return std::move(buf);
        }

        Buffer get_data_from_unversal_packet(const Buffer & buf) 
        {
            const std::size_t size = 1 /* header flags */ 
                + get_packet_frame_number_size(buf) 
                + get_packet_frme_tag_size(buf)
                + 1 /* data packet falgs */;
            return static_cast<Buffer>(buf[size]);
        }

        PacketBuilder & set_data_packet_header(PacketBuilder & builder)
        {
            builder.setPacketTag('D');
            return builder;
        }

        PacketBuilder::PacketBuilder() 
            : _packetFlags(0)
            , _packetTag(0)
            , _frameNumber(0)
            , _packetTagOffset(0)
            , _contentOffset(0)
            , _packetTagSize(0)
            , _frameNumberSize(0)
            , _isPartial(false)
            , _offset(0)
        {}

        PacketBuilder::~PacketBuilder() 
        {}

        void PacketBuilder::setPacketTag(const void * data, std::size_t size_) 
        {
            assert(size_ == 1 || size_ == 2);

            if (size_ > 1) {
                _packetTag = *reinterpret_cast<const uint16_t*>(data);
            }
            else {
                _packetTag = *reinterpret_cast<const uint8_t*>(data);
            }
            _packetTagSize = size_;
            _contentOffset = _packetTagOffset + _packetTagSize;
        }

        PacketBuilder & PacketBuilder::setFrameNumber(uint64_t frameNumber)
        {
            _frameNumber = frameNumber;
            _packetFlags &= (~eFNB6Bytes);
            if (frameNumber > (std::numeric_limits<uint32_t>::max)()) {
                _packetFlags |= eFNB6Bytes;
                _frameNumberSize = 6;
            }
            else if (frameNumber > (std::numeric_limits<uint16_t>::max)()) {
                _packetFlags |= eFNB4Bytes;
                _frameNumberSize = 4;
            }
            else if (frameNumber > (std::numeric_limits<uint8_t>::max)()) {
                _packetFlags |= eFNB2Bytes;
                _frameNumberSize = 2;
            }
            else {
                _frameNumberSize = 1;
            }
            _packetTagOffset = 1 /* flags */+ _frameNumberSize;
            _contentOffset = _packetTagOffset + _packetTagSize;
            return *this;
        }

        MutableBuffer PacketBuilder::build(const void * data, std::size_t size, std::size_t reserveSize) const 
        {
            MutableBuffer r;
            r.reserve(_contentOffset + size + reserveSize)
                .append(_packetFlags)
                .append(&_frameNumber, _frameNumberSize)
                .append(&_packetTag, _packetTagSize)
                .append(data, size);
            return std::move(r);
        }

        MutableBuffer create_unversal_data_part_packet(PacketBuilder & builder,
            const void * data, size_t size) 
        {
            const auto kMaxDataSize = kMinMtu - builder.contentOffset() + 1 /* data flags */;
            MutableBuffer buf;
            if (size > kMaxDataSize) {
                uint8_t extra[2];
                extra[0] = ePartialBegin | eLPID1Bytes;
                builder.setLargePacketId(kLPIDGenerator(kRandomEngine));
                builder.setPartial();
                extra[1] = builder.largePacketId();
                buf = builder.build(extra, sizeof(extra), kMaxDataSize);
                builder.setOffset(kMaxDataSize);
            }
            else {
                if (builder.isPartial()) {
                    uint8_t extra[2];
                    extra[0] = ePartialBegin | ePartialEnd | eLPID1Bytes;
                    extra[0] = builder.largePacketId();
                    buf = builder.build(extra, sizeof(extra), kMaxDataSize);
                }
                else {
                    uint8_t flags = 0;
                    buf = builder.build(&flags, sizeof(flags), size);
                }
                builder.setOffset(size);
            }
            buf.append(data, size);
            return std::move(buf);
        }

        Buffer get_frame_buffer(Buffer buf) 
        {
            const std::size_t size = 1 /* header flags */
                + get_packet_frame_number_size(buf)
                + get_packet_frme_tag_size(buf);

            return static_cast<Buffer>(buf[size]);
        }
        PacketAssembly::PacketAssembly()
            : _buffers()
        {}

        PacketAssembly::~PacketAssembly()
        {}

        bool PacketAssembly::operator()(const Buffer & buffer)
        {
            auto content = protocol::get_frame_buffer(buffer);

            uint8_t flags = static_cast<uint8_t>(content[0]);
            if (flags == 0) {
                _buffers.push_back(static_cast<Buffer>(content[1]));
                return true;
            }
            else {
#if 0
                if (flags & ePartialBegin) {
                    if (flags & ePartialEnd) {
                        
                    }
                    else {
                        if(flags)
                        _lastLargePacketId
                        _partialBuffers.push_back(buffer);
                    }
                }
#else
                // Brian.Wang todo [30/10/2020] 
                assert(false);
#endif
            }
            return false;
        }

        Buffer PacketAssembly::fetch()
        {
            Buffer r(_buffers.front());
            _buffers.pop_front();
            return std::move(r);
        }
    }


}