#pragma once

#include <mutex>
#include <list>
#include <functional>
#include "data_version"
#include "MocapApi.h"
#include <libdu.h>
#include <cstring>
#include <cassert>

namespace MocapApi {

#pragma warning(push)
#pragma warning(disable:4200)
#pragma pack(push, 1)

    namespace bvh {
        // DataVersion : 1.0.0.3
        struct BVH_PIPE_DATA_FRAME
        {
            uint16_t BvhHeaderToken1;  // Package start token: 0xDDFF
            DataVersion DataVersion;    // Version of community data format. e.g.: 1.0.0.2
            uint32_t DataCount;        // Values count, 180 for without disp data
            int32_t  WithDisp;         // With/out dispement
            int32_t  WithReference;    // With/out reference bone data at first
            int32_t AvatarIndex;      // Avatar index
            uint8_t  AvatarName[32];   // Avatar name
            uint32_t Reserved1;        // Reserved, only enable this package has 64bytes length
            uint32_t Reserved2;        // Reserved, only enable this package has 64bytes length
            uint16_t BvhHeaderToken2;  // Package end token: 0xEEFF
            float  vMotionData[0];
        };

        // DataVersion : 1.1.0.1
        struct BVH_PIPE_DATA_FRAME_EX
        {
            uint16_t BvhHeaderToken1;  // Package start token: 0xDDFF
            DataVersion DataVersion;    // Version of community data format. e.g.: 1.0.0.2
            uint16_t DataCount;        // Values count, 180 for without disp data
            int8_t   WithDisp;         // With/out dispement
            int8_t   WithReference;    // With/out reference bone data at first
            uint32_t AvatarIndex;      // Avatar index
            uint8_t  AvatarName[32];   // Avatar name
            uint32_t FrameIndex;
            uint32_t Rotation;
            uint32_t Timecode;        // SMPTE timecode
            uint32_t TimecodeSubframe; // timecode sub-frame data
            uint16_t BvhHeaderToken2;  // Package end token: 0xEEFF
            float  vMotionData[0];
        };
        struct BVH_PIPE_DATA_FRAME_V_3 {
          uint16_t BvhHeaderToken1;  // Package start token: 0xDDFF
          DataVersion
              DataVersion;  // Version of community data format. e.g.: 3.0.0.0
          uint16_t DataCount;  // Values count, 180 for without disp data
          uint32_t FrameIndex;
          uint32_t AvatarIndex;       // Avatar index
          uint8_t AvatarName[32];     // Avatar name
          uint8_t WithDisp : 1;       // With/out dispement
          uint8_t WithReference : 1;  // With/out reference bone data at first
          uint8_t Rotation : 3;
          uint8_t WithTimecode : 1;
          uint8_t Reserved0 : 2;
          uint8_t TimecodeType : 3;  // 0:smpte time,1:system time，2: ptp time
          uint8_t Reserved1 : 5;
          uint64_t Timecode;
          uint32_t ExtraData;
          uint16_t BvhHeaderToken2;  // Package end token: 0xEEFF
          float vMotionData[0];
        };

        typedef struct _RigidBodyData {

            int _id;
            int _actorId;
            int _boneId;
            int _status;
            float _position[3];// xyz [2/10/2020 brian.wang]
            float _rotation[4];// xyzw [2/10/2020 brian.wang]
        } RigidBodyData;

        typedef struct _RigidBodyDatas
        {
            uint32_t _size;
            RigidBodyData _data[0];
        } RigidBodyDatas;

#pragma pack(pop)
#pragma warning(pop)

        extern const DataVersion kV1_1_0_0;
        extern const DataVersion kV2_0_0_0;
        extern const DataVersion kV2_1_0_3;
        extern const DataVersion kV2_1_0_4;

        enum {
            kBvh1Tag = 0xDDFF,
            kBvh2Tag = 0xEEFF,
        };

        class PackageBase
        {
        public:
            PackageBase();

            explicit PackageBase(std::size_t size_, void * data)
                : _size(size_), _data(data)
            {}

            virtual ~PackageBase();

            std::size_t size(void) const
            {
                return _size;
            }

            virtual bool init(const void* data, std::size_t size) = 0;

            virtual uint32_t avatarIndex(void) const = 0;

            virtual const char* avatarName(void) const = 0;

            virtual const float* motionData(void) const = 0;

            const DataVersion& version() const {
              return reinterpret_cast<const BVH_PIPE_DATA_FRAME*>(_data)->DataVersion;
            }

            virtual uint32_t numberOfChannels(EMCPJointTag jointTag) const = 0;

            virtual bool hasTransformation(EMCPJointTag jointTag) const = 0;

            template<typename FrameType>
            const FrameType* initWithPackage(const FrameType& frm) 
            {
                assert(_size >= sizeof(FrameType));
                _data = operator new (_size);
                std::memcpy(_data, reinterpret_cast<const void*>(&frm), _size);
                return reinterpret_cast<const FrameType*>(_data);
            }

            std::size_t numberOfEntites() const 
            {
                return 1;
            }

        protected:
            std::size_t _size = 0;
            void* _data = nullptr;
        };

        struct ContactPointData {
          uint32_t bone_id;
          uint32_t lowest_index;
          float points[10][3];
        };

        template<typename BVH_FRAME>
        class PackageT
            : public PackageBase
        {
        public:
            PackageT()
                : PackageBase()
                , _frameEntry()
            {}

            ~PackageT()
            {
            }

            bool init(const void* data, std::size_t size)
            {
                _size = calcSize(*reinterpret_cast<const BVH_FRAME*>(data));
                if (_size <= size) {
                  _frameEntry = PackageBase::initWithPackage(
                      *reinterpret_cast<const BVH_FRAME*>(data));
                    return true;
                }
                else {
                    _size = 0;
                    return false;
                }
            }

            void copyFrame(const BVH_FRAME& frame) {
              _frameEntry = PackageBase::initWithPackage(frame);
            }

            uint32_t avatarIndex(void) const
            {
                return _frameEntry->AvatarIndex;
            }

            const char* avatarName(void) const
            {
                return reinterpret_cast<const char*>(_frameEntry->AvatarName);
            }

            const float* motionData(void) const
            {
                return reinterpret_cast<const float*>(_frameEntry->vMotionData);
            }

            uint32_t numberOfChannels(EMCPJointTag jointTag) const
            {
                return (jointTag == JointTag_Hips) ? 6 : ((0 != _frameEntry->WithDisp) ? 6 : 3);
            }

            bool hasTransformation(EMCPJointTag jointTag) const
            {
                return (jointTag == JointTag_Hips) ? true : ((0 != _frameEntry->WithDisp) ? true : false);
            }

            const BVH_FRAME& package() const
            {
                return *_frameEntry;
            }

            static std::size_t calcSize(const BVH_FRAME& frame)
            {
                return sizeof(BVH_FRAME) + frame.DataCount * sizeof(float);
            }

        private:
            const BVH_FRAME* _frameEntry;

        };

        class Package_V2
            : public PackageT<BVH_PIPE_DATA_FRAME_EX>
        {
        public:

            using Super = PackageT<BVH_PIPE_DATA_FRAME_EX>;

            using Super::package;

            Package_V2();

            ~Package_V2();

            bool init(const void* data, std::size_t size);

            const RigidBodyDatas& getRigidBodyDatas() const;

            const BVH_PIPE_DATA_FRAME_EX & dataHeader() const;

            bool hasGroundingInfo() const;

            using ContactPointDatas = std::basic_string_view<ContactPointData>;

            ContactPointDatas groundablePoints()const;

            using Bones = std::basic_string_view<uint32_t>;
            Bones groundingBones()const;

            using Super::_size;

        private:
          bool calcSize(const void * data, std::size_t size);
        };

        class Package_V3 : public PackageT<BVH_PIPE_DATA_FRAME_V_3> {
         public:
          using Super = PackageT<BVH_PIPE_DATA_FRAME_V_3>;

          using Super::package;

          Package_V3();

          ~Package_V3();

          bool init(const void* data, std::size_t size);

          const RigidBodyDatas& getRigidBodyDatas() const;

          const BVH_PIPE_DATA_FRAME_EX& dataHeader() const;

          bool hasGroundingInfo() const;

          using ContactPointDatas = std::basic_string_view<ContactPointData>;

          ContactPointDatas groundablePoints() const;

          using Bones = std::basic_string_view<uint32_t>;
          Bones groundingBones() const;

          using Super::_size;

         private:
          bool calcSize(const void* data, std::size_t size);
        };

        using PackageArrivedCallback = std::function<void(std::shared_ptr<PackageBase> package)>;

        class PackageParser
        {
        public:

            PackageParser(PackageArrivedCallback callback);

            ~PackageParser();

            int parse(const libdu::Buffer& buffer);

            template<typename Buffer>
            void parse(const Buffer& buffer)
            {
                auto pos = _bytes.size();
                _bytes.resize(pos + buffer.size());
                buffer.copyTo(&_bytes[pos], buffer.size());
                parseCache();
            }

        private:
            std::string _bytes;
            PackageArrivedCallback _callback;

            void parseCache();
        };
    }
}

namespace libdu {
    template<>
    struct is_reinterpretable_class<MocapApi::bvh::BVH_PIPE_DATA_FRAME_EX>
        : public std::true_type
    {
    };
}