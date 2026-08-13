#pragma once
#include "MocapApi.h"
#include "package_cache.h"
#include "handle_manager.hpp"
#include "alice_package.h"
#include <map>

namespace MocapApi {

    namespace alice
    {
        enum class DataType : uint16_t
        {
            Sensor,
            Marker,
            RigidBody,
            PWR,
        };

        class CMCPBasicData : public PackageCache::AbstractHandler
        {
        public:
            void operator()(std::shared_ptr<bvh::PackageBase> bvh_) {};
            void operator()(std::shared_ptr<const calc::Package> calc_) {};
            void operator()(std::shared_ptr<tracker::TrackerBase> tracker_) {};

            virtual uint64_t handle() = 0;

        protected:
            uint64_t _handle = 0;
            uint64_t _timestamp;
        };

        class CMCPMarkerReceiver : public CMCPBasicData
            , public std::enable_shared_from_this<CMCPMarkerReceiver>
        {
        public:
            uint64_t handle() override final;
            void operator()(std::shared_ptr<MocapCacheNecessary> alice_);
        };

        class CMCPIMUReceiver : public CMCPBasicData
            , public std::enable_shared_from_this<CMCPIMUReceiver>
        {
        public:
            uint64_t handle() override final;
            void operator()(std::shared_ptr<MocapCacheNecessary> alice_);
        };

        class CMCPRigidbodyReceiver : public CMCPBasicData
            , public std::enable_shared_from_this<CMCPRigidbodyReceiver>
        {
        public:
            uint64_t handle() override final;
            void operator()(std::shared_ptr<MocapCacheNecessary> alice_);
        };

        class CMCPPWRReceiver : public CMCPBasicData
            , public std::enable_shared_from_this<CMCPPWRReceiver>
        {
        public:
            uint64_t handle() override final;
            void operator()(std::shared_ptr<MocapCacheNecessary> alice_);
        };
    }
   
    namespace alice {
        class IMUDataStore : public IMCPSensorModule
            , public base::handle_manager<CMCPIMUReceiver, MCPSensorModuleHandle_t>
        {
        public:
            uint64_t registerBatch(std::weak_ptr<CMCPIMUReceiver> batch);

        public:
            EMCPError GetSensorModulePosture(float* x, float* y, float* z, float* w, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleAngularVelocity(float* x, float* y, float* z, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleAcceleratedVelocity(float* x, float* y, float* z, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleId(uint32_t* id, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleCompassValue(float* x, float* y, float* z, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleTemperature(float* temperature, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModulePostureTimeCode(
              uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate,
              MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModulePostureTime(
              uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond,
              MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleBoundBone(EMCPJointTag * bone, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleMagEnvValue(
                EMCPMagEnv* pMagEnvValue, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSesnorModulePacketRate(
                float* pRate, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleSerialNumber(
                const char** serialNumber,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleFirmwareVersionString(
                const char** firmwareVersion,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleFirmwareVersion(
                uint32_t* major, uint32_t* minor, uint32_t* revision,
                uint32_t* build,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;
        };

        class MarkerDataStore : public IMCPMarker
            , public base::handle_manager<CMCPMarkerReceiver, MCPMarkerHandle_t>
        {
        public:
            uint64_t registerBatch(std::weak_ptr<CMCPMarkerReceiver> batch);

        public:
            EMCPError GetMarkerPosition(float* x, float* y, float* z, MCPMarkerHandle_t handle) override final;
        };

        class RigidbodyDataStore : public IMCPRigidBody
            , public base::handle_manager<CMCPRigidbodyReceiver, MCPRigidBodyHandle_t>
        {
        public:
            uint64_t registerBatch(std::weak_ptr<CMCPRigidbodyReceiver> batch);

        public:
            EMCPError GetRigidBodyRotation(float* x, float* y, float* z, float* w, MCPRigidBodyHandle_t ulRigidBodyHandle) override final;
            EMCPError GetRigidBodyPosition(float* x, float* y, float* z, MCPRigidBodyHandle_t ulRigidBodyHandle) override final;
            EMCPError GetRigidBodyStatus(int* status, MCPRigidBodyHandle_t ulRigidBodyHandle) override final;
            EMCPError GetRigidBodyId(int* id, MCPRigidBodyHandle_t ulRigidBodyHandle) override final;
            EMCPError GetRigidBodyJointTag(EMCPJointTag* jointTag_, MCPRigidBodyHandle_t ulRigidBodyHandle) override final;
            EMCPError GetRigidBodyAxisAngle(float* x, float* y, float* z, float* angle, MCPRigidBodyHandle_t ulRigidBodyHandle) override final;
            EMCPError GetRigidBodyType(uint32_t* type, MCPRigidBodyHandle_t ulRigidBodyHandle) override final;
            EMCPError GetRigidBodyName(const char** name, MCPRigidBodyHandle_t ulRigidBodyHandle) override final;
        };

        class PWRDataStore : public IMCPPWR
            , public base::handle_manager<CMCPPWRReceiver, MCPPWRHandle_t>
        {
        public:
            uint64_t registerBatch(std::weak_ptr<CMCPPWRReceiver> batch);

        public:
            EMCPError GetPWRId(uint32_t* id, MCPPWRHandle_t handle) override final;
            EMCPError GetPWRStatus(int* status, MCPPWRHandle_t handle) override final;
            EMCPError GetPWRPosition(float* x, float* y, float* z, MCPPWRHandle_t handle) override final;
            EMCPError GetPWRQuaternion(float* w, float* x, float* y, float* z, MCPPWRHandle_t handle) override final;
        };

        class AliceDataBus : public IMCPAliceHub
            , public base::handle_manager<IMCPAliceHub, MCPAliceBusHandle_t>
        {
        public:
            void updateStore(IMUDataRecord* data, uint64_t timestamp);
            void updateStore(MarkerDataRecord* data, uint64_t timestamp);
            void updateStore(RigidbodyDataRecord* data, uint64_t timestamp);
            void updateStore(TrackerDataRecord* data, uint64_t timestamp);

        public:
            EMCPError GetSensorModuleId(uint32_t* id, MCPSensorModuleHandle_t handle);
            EMCPError GetSensorQuat(float* x, float* y, float* z, float* w, MCPSensorModuleHandle_t handle);
            EMCPError GetSensorAngularVelocity(float* x, float* y, float* z, MCPSensorModuleHandle_t handle);
            EMCPError GetSensorAcceleratedVelocity(float* x, float* y, float* z, MCPSensorModuleHandle_t handle);

        public:
            EMCPError GetMarkerPosition(float* x, float* y, float* z, MCPMarkerHandle_t handle);

        public:
            EMCPError GetRigidBodyId(int* id, MCPRigidBodyHandle_t handle);
            EMCPError GetRigidBodyRotation(float* x, float* y, float* z, float* w, MCPRigidBodyHandle_t handle);
            EMCPError GetRigidBodyPosition(float* x, float* y, float* z, MCPRigidBodyHandle_t handle);
            EMCPError GetRigidBodyAxisAngle(float* x, float* y, float* z, float* angle, MCPRigidBodyHandle_t handle);
            EMCPError GetRigidBodyType(uint32_t* type, MCPRigidBodyHandle_t handle);
            EMCPError GetRigidBodyName(const char** name, MCPRigidBodyHandle_t handle);

        public:
            EMCPError GetPWRId(uint32_t* id, MCPPWRHandle_t handle);
            EMCPError GetPWRStatus(int* status, MCPPWRHandle_t handle);
            EMCPError GetPWRPosition(float* x, float* y, float* z, MCPPWRHandle_t handle);
            EMCPError GetPWRQuaternion(float* x, float* y, float* z, float* w, MCPPWRHandle_t handle);

        public:
            EMCPError GetSensorModuleList(MCPSensorModuleHandle_t* pHandles, uint32_t* nHandles) override final;
            EMCPError GetSensorModuleTimestamp(uint64_t* timestamp) override final;
            EMCPError GetMarkerList(MCPMarkerHandle_t* pHandles, uint32_t* nHandles) override final;
            EMCPError GetMarkerTimestamp(uint64_t* timestamp) override final;
            EMCPError GetRigidBodyList(MCPRigidBodyHandle_t* pHandles, uint32_t* nHandles) override final;
            EMCPError GetRigidBodyTimestamp(uint64_t* timestamp) override final;
            EMCPError GetPWRList(MCPPWRHandle_t* pHandles, uint32_t* nHandles) override final;
            EMCPError GetPWRTimestamp(uint64_t* timestamp) override final;

        private:
            void SyncDataAndHandleRecord(DataType type);

            static_assert(std::is_same<MCPSensorModuleHandle_t, uint64_t>::value
                && std::is_same<MCPMarkerHandle_t, uint64_t>::value
                && std::is_same<MCPRigidBodyHandle_t, uint64_t>::value
                && std::is_same<MCPPWRHandle_t, uint64_t>::value
                , "Address type changed, need update function<GetItemList> input param");
            EMCPError GetItemList(DataType type, uint64_t* firstPtr, uint32_t* count);

        private:
            static constexpr uint64_t SensorHandleShadow = (uint64_t)0x77EE0001 << 32;
            static constexpr uint64_t MarkerHandleShadow = (uint64_t)0x77EE0002 << 32;
            static constexpr uint64_t RigidbodyHandleShadow = (uint64_t)0x77EE0003 << 32;
            static constexpr uint64_t PWRHandleShadow = (uint64_t)0x77EE0004 << 32;

        private:
            IMUDataRecord _sensor;
            uint64_t _sensor_timestamp;
            std::vector<MCPSensorModuleHandle_t> _sensor_handles;

            MarkerDataRecord _markers;
            uint64_t _marker_timestamp;
            std::vector<MCPMarkerHandle_t> _marker_handles;

            RigidbodyDataRecord _rigidbody;
            uint64_t _rigidbody_timestamp;
            std::vector<MCPRigidBodyHandle_t> _rigidbody_handles;

            TrackerDataRecord _pwr;
            uint64_t _pwr_timestamp;
            std::vector<MCPPWRHandle_t> _pwr_handles;
        };

        class Manager
        {
        public:
            static Manager* get();

        public:
            inline IMUDataStore* getImuStore() { return &_imuStore; }
            inline MarkerDataStore* getMarkerStore() { return &_markerStore; }
            inline RigidbodyDataStore* getRigidbodyStore() { return &_rigidbodyStore; }
            inline PWRDataStore* getPWRStore() { return &_pwrStore; }
            inline AliceDataBus* getAliceDataBus() { return &_dataBus; }

        protected:
            Manager() = default;

        private:
            IMUDataStore _imuStore;
            MarkerDataStore _markerStore;
            RigidbodyDataStore _rigidbodyStore;
            PWRDataStore _pwrStore;
            AliceDataBus _dataBus;
        };
    }
}