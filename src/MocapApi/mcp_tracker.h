#pragma once
#include "MocapApi.h"
#include <memory>
#include <list>
#include "tracker_application.h"
#include "mcp_settings.h"
#include "handle_manager.hpp"
#include "package_cache.h"
#include "DataDefine.h"
#include <src/libdu/libdu.h>
#include <string>
// #include "message_send.h"
#include "bvh_euler_2_quat.h"
#include "coordinate_system.h"

// #pragma comment(lib,"ws2_32.lib")

namespace MocapApi {

    class CoordinateSystem;
    class Socket;
    namespace bidirection {
        struct JSON_MESSAGE;
    }

    class CMCPTracker
        : public PackageCache::AbstractHandler
        , public std::enable_shared_from_this<CMCPTracker>
    {
    public:

        explicit CMCPTracker(std::shared_ptr<Socket> socket_);

        ~CMCPTracker();

        void update(std::shared_ptr<tracker::TrackerBase> trackerFrame);
        void updateConfig(std::shared_ptr<tracker::TrackerBase> trackerFrame);

        MCPTrackerHandle_t handle();

        EMCPError GetTrackerRotation(float* x, float* y, float* z, float* w, const char* deviceName);
            
        EMCPError GetTrackerPosition(float * x, float * y, float * z, const char* deviceName);

        EMCPError GetTrackerEulerAng(float* x, float* y, float* z, const char* deviceName);

        EMCPError getTimeCode(uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* frame, uint32_t* rate);

        EMCPError GetDeviceCount(int* devCount);

        EMCPError GetDeviceName(int index, const char** name);

        EMCPError ReqConfigSyn();

        EMCPError SendMessageData(const char* message, int len);

        void setCoordinateSystem(std::shared_ptr<CoordinateSystem> coordinateSystem);

        void setBvhEuler2Quat(std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat);

        void operator()(std::shared_ptr<bvh::PackageBase> bvh_);

        void operator()(std::shared_ptr<const calc::Package> calc_);

        void operator()(std::shared_ptr<tracker::TrackerBase> tracker_);

        void operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_);


        class Manager
            : public IMCPTracker
            , public base::handle_manager<CMCPTracker, MCPTrackerHandle_t>
        {
        public:
            static Manager* get();

            MCPTrackerHandle_t registerTracker(std::weak_ptr<CMCPTracker> track);

            EMCPError GetTrackerRotation(float* x, float* y, float* z, float* w, const char* deviceName,
                MCPTrackerHandle_t ulTrackerHandle);

            EMCPError GetTrackerPosition(float* x, float* y, float* z, const char* deviceName,
                MCPTrackerHandle_t ulTrackerHandle);

            EMCPError GetTrackerEulerAng(float* x, float* y, float* z, const char* deviceName,
                MCPTrackerHandle_t ulTrackerHandle);

            EMCPError GetTimeCode(
                uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* frame, uint32_t* rate,
                MCPTrackerHandle_t ulTrackerHandle);

            EMCPError GetDeviceCount(int* devCount,
                MCPTrackerHandle_t ulTrackerHandle);

            EMCPError GetDeviceName(int index, const char** name,
                MCPTrackerHandle_t ulTrackerHandle);

            EMCPError ReqConfigSyn(MCPTrackerHandle_t ulTrackerHandle);

            EMCPError SendMessageData(const char* message, int len,
                MCPTrackerHandle_t ulTrackerHandle);


        private:
            Manager();

            ~Manager();
        };

    private:
        MCPTrackerHandle_t _handle;
        std::shared_ptr<tracker::TrackerBase> _trackerFrame;
        std::shared_ptr<CoordinateSystem> _coordinateSystem;
        std::shared_ptr<BvhEuler2Quat> _eulerToQuat;

        std::map<std::string, int> deviceName2ID;
        std::map<int, std::string> deviceID2Name;
        std::map<std::string, int> allDeviceName2ID;
        std::map<int, std::string> allDeviceID2Name;
        std::map<int, std::string> tmp_deviceID2Name;
        std::vector<std::string> deviceVec;
        std::shared_ptr<Socket> _socket;

    private:
        void init();
        void deleteNoDataDevice(std::map<int,TrackerData> dataMap);
        void updateDeviceNameMap(const JSON_MESSAGE & json_message);
    };
}