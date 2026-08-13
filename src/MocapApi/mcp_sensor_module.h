#pragma once

#include "MocapApi.h"
#include "handle_manager.hpp"
#include "calc_package.h"
#include <nlohmann/json.hpp>

namespace MocapApi {
struct JSON_MESSAGE;
    class CMCPSensorModule
    {
    public:
        explicit CMCPSensorModule(const JSON_MESSAGE & msg);
        CMCPSensorModule();
        ~CMCPSensorModule();

        EMCPError getPosture(float * x, float * y, float * z, float * w);

        EMCPError getAngularVelocity(float * x, float * y, float * z);

        EMCPError getAcceleratedVelocity(float * x, float * y, float * z);

        EMCPError getId(uint32_t * id);

        EMCPError getBoundBone(EMCPJointTag * bone);

        EMCPError getCompassValue(float * x, float * y, float * z);

        EMCPError getTemperature(float * temperature);

        EMCPError getPostureTime(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond);

        EMCPError getPostureTimeCode(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate);

        EMCPError getMagEnvValue(EMCPMagEnv* pMagEnvValue);

        EMCPError getPacketRate(float* pRate);

        void updatePosture(calc::Package::iterator iterator_, 
            std::shared_ptr<const calc::Package> package_);

        void update(const nlohmann::json & msg);

        EMCPError serialNumber(
            const char** serialNumber);
        EMCPError firmwareVersionString(
            const char** firmwareVersion);
        EMCPError firmwareVersion(
            uint32_t* major, uint32_t* minor, uint32_t* revision,
            uint32_t* build);

        class Manager
            : public IMCPSensorModule
            , public base::handle_manager<CMCPSensorModule, MCPSensorModuleHandle_t>
        {
        public:

            static Manager * get();

            EMCPError GetSensorModulePosture(float * x, float * y, float * z, float * w,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;

            EMCPError GetSensorModuleAngularVelocity(float * x, float * y, float * z,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;

            EMCPError GetSensorModuleAcceleratedVelocity(float * x, float * y, float * z,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;

            EMCPError GetSensorModuleId(uint32_t * id, 
                MCPSensorModuleHandle_t sensorModuleHandle) override final;

            EMCPError GetSensorModuleCompassValue(float * x, float * y, float * z,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;

            EMCPError GetSensorModuleTemperature(float * temperature,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;

            EMCPError GetSensorModulePostureTimeCode(
              uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate,
              MCPSensorModuleHandle_t sensorModuleHandle) override final;

            EMCPError GetSensorModulePostureTime(
              uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond,
              MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleBoundBone(EMCPJointTag * bone, MCPSensorModuleHandle_t sensorModuleHandle) override final;
            EMCPError GetSensorModuleMagEnvValue(
                EMCPMagEnv* pMagEnvValue, MCPSensorModuleHandle_t sensorModuleHandle)override final;;
            EMCPError GetSesnorModulePacketRate(
                float* pRate, MCPSensorModuleHandle_t sensorModuleHandle) override final;;
            EMCPError GetSensorModuleSerialNumber(
                const char** serialNumber,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;;
            EMCPError GetSensorModuleFirmwareVersionString(
                const char** firmwareVersion,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;;
            EMCPError GetSensorModuleFirmwareVersion(
                uint32_t* major, uint32_t* minor, uint32_t* revision,
                uint32_t* build,
                MCPSensorModuleHandle_t sensorModuleHandle) override final;

        private:

            Manager();

            ~Manager();
        };

        CMCPSensorModule(const CMCPSensorModule & other) = delete;
                
        CMCPSensorModule& operator= (const CMCPSensorModule & other) = delete;
                
        CMCPSensorModule(CMCPSensorModule && other) = delete;
                
        CMCPSensorModule& operator= (CMCPSensorModule && other) = delete;

    private:
        friend class base::handle_manager<CMCPSensorModule, MCPSensorModuleHandle_t>;
        MCPSensorModuleHandle_t _handle = 0;
        std::shared_ptr<const calc::Package> _package;
        calc::Package::iterator _iterator;
        struct SensorModule;
        std::unique_ptr<SensorModule> _data; 
    };
}