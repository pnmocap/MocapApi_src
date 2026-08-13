#pragma once
#include "alice_protocal.h"
#include "libdu.h"
#include <unordered_map>
#include <cstring>

namespace MocapApi {

    namespace alice
    {
        using namespace ::alice;
        constexpr uint32_t ImuPackageIndex = 0x77FF0000;
        constexpr uint32_t MarkerPackageIndex = 0x77FF0001;
        constexpr uint32_t TrackerPackageIndex = 0x77FF0002;
        constexpr uint32_t RigidbodyPackageIndex = 0x77FF0003;


        using IMUDataRecord = std::unordered_map<uint32_t, ::alice::IMUDataItem_V1>;
        // 内部统一用 V2 存储；接收时保留对 RigidBodyDataItem_V1 的解析，旧数据会转换为 V2
        using RigidbodyDataRecord = std::unordered_map<uint32_t, ::alice::RigidBodyDataItem_V2>;
        //using TrackerDataRecord = std::unordered_map<uint32_t, ::alice::TrackerDataItem_V1>;
        using TrackerDataRecord = std::unordered_map<uint32_t, ::alice::TrackerDataItem_V2>;
        using MarkerDataRecord = std::unordered_map<uint32_t, ::alice::MarkerDataItem_V1>;

        struct MocapCacheNecessary
        {
            virtual uint32_t avatarIndex() const = 0;
            virtual std::size_t numberOfEntites() const { return _count; };

            size_t _count;
        };

        struct ImuPackage : public MocapCacheNecessary
        {
            virtual uint32_t avatarIndex() const final override { return ImuPackageIndex; }
            uint64_t _timestamp;
            IMUDataRecord _record;
        };

        struct MarkerPackage : public MocapCacheNecessary
        {
            virtual uint32_t avatarIndex() const final override { return MarkerPackageIndex; }
            uint64_t _timestamp;
            MarkerDataRecord _record;
        };

        struct TrackerPackage : public MocapCacheNecessary
        {
            virtual uint32_t avatarIndex() const final override { return TrackerPackageIndex; }
            uint64_t _timestamp;
            TrackerDataRecord _record;
        };

        struct RigidbodyPackage : public MocapCacheNecessary
        {
            virtual uint32_t avatarIndex() const final override { return RigidbodyPackageIndex; }
            uint64_t _timestamp;
            RigidbodyDataRecord _record;
        };

        using IMUDataCallback = std::function<void(std::shared_ptr<ImuPackage>)>;
        using RigidBodyDataCallback = std::function<void(std::shared_ptr<RigidbodyPackage>)>;
        using TrackerDataCallback = std::function<void(std::shared_ptr<TrackerPackage>)>;
        using MarkerDataCallback = std::function<void(std::shared_ptr<MarkerPackage>)>;

        class Parser
        {
        public:
            inline void setIMUParseFinishedCallback(IMUDataCallback func) { _imuCallback = func; }
            inline void setRigidbodyParseFinishedCallback(RigidBodyDataCallback func) { _rigidbodyCallback = func; }
            inline void setTrackerParseFinishedCallback(TrackerDataCallback func) { _trackerCallback = func; }
            inline void setMarkerParseFinishedCallback(MarkerDataCallback func) { _markerCallback = func; }

        public:
            int unpack(const libdu::Buffer& buffer);

            template<typename Type, typename Item>
            void recv_buf_deal(ADLayoutHeader* descrip, int& offset, const uint64_t& timestamp, std::function<void(std::shared_ptr<Type>)>& callback)
            {
                char* start = (char*)descrip + sizeof(ADLayoutHeader);
                if (callback)
                {
                    auto loader = std::make_shared<Type>();
                    loader->_timestamp = timestamp;
                    
                    for (int i = 0; i < descrip->count; ++i)
                    {
                        auto* formatSrc = reinterpret_cast<Item*>(start);
                        auto& record = loader->_record[formatSrc->id];
                        memcpy(&record, formatSrc, sizeof(Item));
                        start += sizeof(Item);
                    }
                    loader->_count = loader->_record.size();
                    callback(loader);
                }
                offset += descrip->count * sizeof(Item) + sizeof(ADLayoutHeader);
            }

            void recv_buf_deal_rigidbody_v1(ADLayoutHeader* descrip, int& offset, const uint64_t& timestamp, RigidBodyDataCallback& callback);

        private:
            IMUDataCallback _imuCallback = nullptr;
            RigidBodyDataCallback _rigidbodyCallback = nullptr;
            TrackerDataCallback _trackerCallback = nullptr;
            MarkerDataCallback _markerCallback = nullptr;
        };
    }
}

namespace libdu {
    template<>
    struct is_reinterpretable_class<::alice::ADTransHeader> : public std::true_type {};
}