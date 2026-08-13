#include "mcp_tracker.h"
#include <cassert>
#include <algorithm>
#include <vector>
#include <map>
#include <array>
#include <sstream>
#include "bvh.h"
#include <iostream>
#include "socket.h"
#include "json_message.hpp"
#include "debug.h"

namespace MocapApi {

    namespace {
        EMCPError decode_time_code(uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* frame, uint32_t* rate, uint32_t time_code)
        {
            if (time_code != 0) {
                struct ltc_timecode_to_pc
                {
                    uint32_t tc_frame_pos : 10;
                    uint32_t tc_sec_pos : 6;
                    uint32_t tc_min_pos : 6;
                    uint32_t tc_hour_pos : 5;
                    uint32_t tc_rate_pos : 5;
                };
                auto tc = *reinterpret_cast<ltc_timecode_to_pc*>(&time_code);
                *frame = tc.tc_frame_pos;
                *second = tc.tc_sec_pos;
                *minute = tc.tc_min_pos;
                *hour = tc.tc_hour_pos;
                *rate = tc.tc_rate_pos;
                return Error_None;
            }
            else {
                *hour = 0.0;
                *minute = 0.0;
                *second = 0.0;
                *frame = 0.0;
                *rate = 0.0;
                return Error_NoneMessage;
            }
        }
    }

    CMCPTracker::CMCPTracker(std::shared_ptr<Socket> socket_)
        : std::enable_shared_from_this<CMCPTracker>()
        , _handle(0)
        , _trackerFrame(nullptr)
        , _coordinateSystem()
        , _socket(socket_)
    {
        init();
    }

    CMCPTracker::~CMCPTracker()
    {
    }

    void CMCPTracker::update(std::shared_ptr<tracker::TrackerBase> trackerFrame)
    {
        _trackerFrame = trackerFrame;
        if (nullptr != _trackerFrame)
        {
            if (_trackerFrame->trackerDatas().size() > 0 && _trackerFrame->trackerDatas().size() != deviceID2Name.size() && deviceID2Name.size() != 0)
            {
                deleteNoDataDevice(_trackerFrame->trackerDatas());
            }
        }
    }

    void CMCPTracker::updateConfig(std::shared_ptr<tracker::TrackerBase> trackerFrame)
    {
        if (auto msgPackage = std::dynamic_pointer_cast<tracker::MessagePackage>(trackerFrame)) {
            updateDeviceNameMap(msgPackage->message());
        }
    }

    void CMCPTracker::setBvhEuler2Quat(std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat)
    {
        _eulerToQuat = bvhEuler2Quat;
    }

    void CMCPTracker::setCoordinateSystem(std::shared_ptr<CoordinateSystem> coordinateSystem)
    {
        _coordinateSystem = coordinateSystem;
    }

    MCPTrackerHandle_t CMCPTracker::handle()
    {
        if (_handle == 0) {
            _handle = Manager::get()->registerTracker(shared_from_this());
        }
        return _handle;
    }

    EMCPError CMCPTracker::GetTrackerRotation(float* x, float* y, float* z, float* w, const char* deviceName)
    {
        int id = 0;
        if (nullptr != _trackerFrame)
        {
            if (deviceName2ID.find(deviceName) != deviceName2ID.end())
            {
                id = deviceName2ID[deviceName];
            }
            else
            {
                *x = 0.0;
                *y = 0.0;
                *z = 0.0;
                *w = 0.0;
                return Error_NoneMessage;
            }
            float eux, euy, euz;
            const auto data_ = _trackerFrame->trackerDatas();
            for (auto& p : data_)
            {
                if (p.first!=id)
                {
                    continue;
                }
                else
                {
                    
                    eux = p.second._eulerAng[0];
                    euy = p.second._eulerAng[1];
                    euz = p.second._eulerAng[2];

                    assert(nullptr != _eulerToQuat);
                    (*_eulerToQuat)(
                        eux,
                        euy,
                        euz,
                        x, y, z, w);
                    return Error_None;
                }
            }
        }
        return Error_NoneMessage;
    }

    EMCPError CMCPTracker::GetTrackerPosition(float* x, float* y, float* z, const char* deviceName)
    {
        int id = 0;
        if (nullptr != _trackerFrame)
        {
            if (deviceName2ID.find(deviceName) != deviceName2ID.end())
            {
                id = deviceName2ID[deviceName];
            }
            else
            {
                *x = 0.0;
                *y = 0.0;
                *z = 0.0;
                return Error_NoneMessage;
            }
            const auto data_ = _trackerFrame->trackerDatas();
            for (auto& p : data_)
            {
                if (p.first != id)
                {
                    continue;
                }
                else
                {
                    *x = p.second._position[0];
                    *y = p.second._position[1];
                    *z = p.second._position[2];

                    if ((*_coordinateSystem)(*x, *y, *z)) 
                    {
                        return Error_None;
                    }

                    return Error_None;
                }
            }
        }
        return Error_NoneMessage;
    }

    EMCPError CMCPTracker::GetTrackerEulerAng(float* x, float* y, float* z, const char* deviceName)
    {
        int id = 0;
        if (nullptr != _trackerFrame)
        {
            if (deviceName2ID.find(deviceName) != deviceName2ID.end())
            {
                id = deviceName2ID[deviceName];
            }
            else
            {
                *x = 0.0;
                *y = 0.0;
                *z = 0.0;
                return Error_NoneMessage;
            }
            const auto data_ = _trackerFrame->trackerDatas();
            for (auto& p : data_)
            {
                if (p.first != id)
                {
                    continue;
                }
                else
                {
                    *x = p.second._eulerAng[0];
                    *y = p.second._eulerAng[1];
                    *z = p.second._eulerAng[2];
                    return Error_None;
                }
            }
        }
        return Error_NoneMessage;
    }

    EMCPError CMCPTracker::getTimeCode(uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* frame, uint32_t* rate)
    {
        if (nullptr != _trackerFrame) 
        {
            return decode_time_code(hour, minute, second, frame, rate, _trackerFrame->timeCode());
        }
        else 
        {
            return Error_NoneMessage;
        }
        return Error_NoneMessage;
    }

    EMCPError CMCPTracker::GetDeviceCount(int* devCount)
    {
        *devCount = deviceID2Name.size();
        return Error_None;
    }

    EMCPError CMCPTracker::GetDeviceName(int index, const char** name)
    {
        assert(nullptr != name);
        if (index > deviceVec.size())
        {
            return Error_NoneMessage;
        }
        *name = deviceVec[index].c_str();
        return Error_None;
    }

    EMCPError CMCPTracker::ReqConfigSyn()
    {
        libdu::MutableBuffer buf;
        buf.resize(sizeof(MESSAGE));
        new (buf.data()) MESSAGE();
        _socket->postMessage(std::move(buf), [](EMCPError) {
            // Brian.Wang todo [18/02/2022] 
            assert(false);
            });
        return Error_None;
    }

    EMCPError CMCPTracker::SendMessageData(const char* message, int len)
    {
        libdu::MutableBuffer buf;
        buf.append(message, len);
        _socket->postMessage(std::move(buf), [] (EMCPError){
            // Brian.Wang todo [18/02/2022] 
            assert(false);
            });
        return Error_None;
    }

    void CMCPTracker::operator()(std::shared_ptr<bvh::PackageBase> bvh_)
    {
        return;
    }

    void CMCPTracker::operator()(std::shared_ptr<const calc::Package> calc_)
    {
        return;
    }

    void CMCPTracker::operator()(std::shared_ptr<tracker::TrackerBase> tracker_)
    {
        assert(nullptr != tracker_);

        _trackerFrame = tracker_;
        update(_trackerFrame);
        updateConfig(tracker_);
    }

    void CMCPTracker::operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_)
    {
        return;
    }

    void CMCPTracker::init()
    {
        uint32_t index_ = 0;
        deviceName2ID.clear();
        deviceID2Name.clear();
        allDeviceName2ID.clear();
        allDeviceID2Name.clear();
#if 0
        messageSender = new MessageSend();
#endif
    }

    void CMCPTracker::updateDeviceNameMap(const JSON_MESSAGE& json_message) 
    {
        const auto & json_ = *json_message._json;
        auto iter = json_.find("devices");
        if (iter != json_.end()) {
            if (iter.value().type() == nlohmann::detail::value_t::array) {
                const auto & devices = iter.value();
                deviceVec.reserve(devices.size());
                std::for_each(devices.begin(), devices.end(),
                    [this](const auto & item) {
                        
                        auto nameIter = item.find("name");
                        auto devIdIter = item.find("devId");
                        if (    nameIter != item.end()
                            &&  devIdIter != item.end()) {
                            deviceVec.push_back(nameIter.value().template get<std::string>());
                            deviceID2Name[devIdIter.value().template get<int>()] = nameIter.value().template get<std::string>();
                            deviceName2ID[nameIter.value().template get<std::string>()] = devIdIter.value().template get<int>();
                            allDeviceID2Name[devIdIter.value().template get<int>()] = nameIter.value().template get<std::string>();
                            allDeviceName2ID[nameIter.value().template get<std::string>()] = devIdIter.value().template get<int>();
                        }
                    });
            }
            else {
                debug::log::get()->error("");
            }
            
        }
        else {
            debug::log::get()->error("");
        }
    }

    void CMCPTracker::deleteNoDataDevice(std::map<int, TrackerData> dataMap)
    {
        deviceVec.clear();
        tmp_deviceID2Name.clear();
        for (auto& da : allDeviceID2Name)
        {
            auto it = dataMap.find(da.first);
            if (dataMap.find(da.first) != dataMap.end())
            {
                tmp_deviceID2Name[da.first] = da.second;
            }
        }
        deviceID2Name.clear();
        deviceID2Name = tmp_deviceID2Name;
        for (auto& device : deviceID2Name)
        {
            deviceVec.push_back(device.second);
        }
    }

    CMCPTracker::Manager* CMCPTracker::Manager::get()
    {
        static Manager sManager;
        return &sManager;
    }

    MCPTrackerHandle_t CMCPTracker::Manager::registerTracker(std::weak_ptr<CMCPTracker> track)
    {
        return insert(track);
    }

    EMCPError CMCPTracker::Manager::GetTrackerRotation(float* x, float* y, float* z, float* w, const char* deviceName,  MCPTrackerHandle_t ulTrackerHandle)
    {
        return run(ulTrackerHandle,
            [&](auto obj) {
                return obj->GetTrackerRotation(x, y, z, w, deviceName);
            });
    }
    EMCPError CMCPTracker::Manager::GetTrackerPosition(float* x, float* y, float* z, const char* deviceName, MCPTrackerHandle_t ulTrackerHandle)
    {
        return run(ulTrackerHandle,
            [&](auto obj) {
                return obj->GetTrackerPosition(x, y, z, deviceName);
            });
    }
    EMCPError CMCPTracker::Manager::GetTrackerEulerAng(float* x, float* y, float* z, const char* deviceName, MCPTrackerHandle_t ulTrackerHandle)
    {
        return run(ulTrackerHandle,
            [&](auto obj) {
                return obj->GetTrackerEulerAng(x, y, z, deviceName);
            });
    }
    EMCPError CMCPTracker::Manager::GetTimeCode(uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* frame, uint32_t* rate, MCPTrackerHandle_t ulTrackerHandle)
    {
        return run(ulTrackerHandle,
            [&](auto obj) {
                return obj->getTimeCode(hour, minute, second, frame, rate);
            });
    }

    EMCPError CMCPTracker::Manager::GetDeviceCount(int* devCount, MCPTrackerHandle_t ulTrackerHandle)
    {
        return run(ulTrackerHandle,
            [&](auto obj) {
                return obj->GetDeviceCount(devCount);
            });
    }

    EMCPError CMCPTracker::Manager::GetDeviceName(int index, const char** name, MCPTrackerHandle_t ulTrackerHandle)
    {
        return run(ulTrackerHandle,
            [&](auto obj) {
                return obj->GetDeviceName(index, name);
            });
    }

    EMCPError CMCPTracker::Manager::ReqConfigSyn(MCPTrackerHandle_t ulTrackerHandle)
    {
        return run(ulTrackerHandle,
            [&](auto obj) {
                return obj->ReqConfigSyn();
            });
    }

    EMCPError CMCPTracker::Manager::SendMessageData(const char* message, int len, MCPTrackerHandle_t ulTrackerHandle)
    {
        return run(ulTrackerHandle,
            [&](auto obj) {
                return obj->SendMessageData(message, len);
            });
    }


    CMCPTracker::Manager::Manager()
    {}

    CMCPTracker::Manager::~Manager()
    {}
}
