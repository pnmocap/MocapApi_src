#include "mcp_settings.h"
#include <cassert>
#include <algorithm>
#include <regex>

namespace MocapApi {

    CMCPSettings::BVH_SETTINGS::BVH_SETTINGS()
        : _bvhData(BvhDataType_Binary)
        , _bvhRotation(BvhRotation_YXZ)
        , _bvhTransformation(BvhTransformation_Enable)
    {}

    CMCPSettings::CMCPSettings()
        : _serverIp()
        , _serverPort(0)
        , _bvhSettings(std::make_unique<BVH_SETTINGS>())
        , _dataType(kBvh)

    {}

    CMCPSettings::~CMCPSettings()
    {}

    const CMCPSettings::BVH_SETTINGS& CMCPSettings::bvhSettings()const
    {
        assert(nullptr != _bvhSettings);
        return *_bvhSettings;
    }

    CMCPSettings::BVH_SETTINGS & CMCPSettings::bvhSettings(EMCPError * error) 
    {
        if (nullptr != _bvhSettings) {
            return *_bvhSettings;
        }
        else {
            _bvhSettings = std::make_unique<BVH_SETTINGS>();
            return *_bvhSettings;
        }
    }

    EMCPError CMCPSettings::setUdp(uint16_t port)
    {
        EMCPError error = (_socketType == kTcp) ? Error_IgnoreTCPSetting : Error_None;
        _socketType = kUdp;
        _localPort = port;
        return error;
    }

    EMCPError CMCPSettings::setUdp(const char* localIp, uint16_t port){
      EMCPError error =
          (_socketType == kTcp) ? Error_IgnoreTCPSetting : Error_None;
      if (port < 1 && port > 65535) {
        return Error_InvalidParameter;
      }
      std::string ipStr = localIp;
      std::regex reg(
          "(?=)(((\\d{1,2})|(1\\d{1,2})|(2[0-4]\\d)|(25[0-5]))\\.){3}((\\d{1,2}"
          ")|(1\\d{1,2})|(2[0-4]\\d)|(25[0-5]))");
      if (!std::regex_match(ipStr, reg)) {
        return Error_InvalidParameter;
      }
      _socketType = kUdp;
      _localPort = port;
      _localIp = localIp;
      return error;
    }

    EMCPError CMCPSettings::setUdpServer(const char* serverIp,
        uint16_t serverPort) 
    {
        //verify ip and port
        if (serverPort < 1 && serverPort>65535)
        {
            return Error_InvalidParameter;
        }

        std::string ipStr = serverIp;
        std::regex reg("(?=)(((\\d{1,2})|(1\\d{1,2})|(2[0-4]\\d)|(25[0-5]))\\.){3}((\\d{1,2})|(1\\d{1,2})|(2[0-4]\\d)|(25[0-5]))(?=)");
        if (!std::regex_match(ipStr, reg))
        {
            return Error_InvalidParameter;
        }
        _socketType = kUdp;
        _serverIp = serverIp;
        _serverPort = serverPort;
        return Error_None;
    }

    EMCPError CMCPSettings::setTcp(const char * serverIp,
        uint16_t serverPort) 
    {
        //verify ip and port
        if (serverPort < 1 && serverPort>65535)
        {
            return Error_InvalidParameter;
        }

        std::string ipStr = serverIp;
        std::regex reg("(?=)(((\\d{1,2})|(1\\d{1,2})|(2[0-4]\\d)|(25[0-5]))\\.){3}((\\d{1,2})|(1\\d{1,2})|(2[0-4]\\d)|(25[0-5]))");
        if (!std::regex_match(ipStr, reg))
        {
            return Error_InvalidParameter;
        }

        EMCPError error = (_socketType == kUdp) ? Error_IgnoreUDPSetting : Error_None;
        _socketType = kTcp;
        _serverIp = serverIp;
        _serverPort = serverPort;
        return error;
    }

    EMCPError CMCPSettings::setBvhRotation(EMCPBvhRotation bvhRotation) 
    {
        EMCPError error = Error_None;
        bvhSettings(&error)._bvhRotation = bvhRotation;
        return error;
    }

    EMCPError CMCPSettings::setBvhTransformation(EMCPBvhTransformation bvhTransformation) 
    {
        EMCPError error = Error_None;
        bvhSettings(&error)._bvhTransformation = bvhTransformation;
        return error;
    }

    EMCPError CMCPSettings::setBvhData(EMCPBvhData bvhData) 
    {
        auto bvhData_ = bvhData & (~BvhDataType_Mask_LegacyHumanHierarchy);
        if (bvhData_ == 1 || bvhData_ == 2) {
            EMCPError error = Error_None;
            bvhSettings(&error)._bvhData = bvhData;
            return error;
        }
        else {
            return Error_InvalidParameter;
        }
    }

    EMCPError CMCPSettings::setCalcData() 
    {
        _dataType = kCalc;
        return Error_None;
    }

    bool CMCPSettings::check() const 
    {
        bool r = true;
        switch (_socketType)
        {
        case kUdp:
            r = (_localPort != 0);
            break;
        case kTcp:
            r = (_serverPort != 0) && (!_serverIp.empty());
            break;
        default:
            break;
        }
        if (r && _dataType == kBvh) {
            r = (nullptr != _bvhSettings);
        }
        return r;
    }


    CMCPSettings::Manager::Manager()
        : _listSettings()
    {}

    CMCPSettings::Manager::~Manager()
    {}

    CMCPSettings::Manager * CMCPSettings::Manager::get()
    {
        static CMCPSettings::Manager sInstance;
        return &sInstance;
    }

    EMCPError CMCPSettings::Manager::CreateSettings(MCPSettingsHandle_t * pSettingsHandle) 
    {
        auto settings = std::make_shared<CMCPSettings>();
        _listSettings.push_back(settings);
        *pSettingsHandle = insert(settings);
        return Error_None;
    }

    EMCPError CMCPSettings::Manager::DestroySettings(MCPSettingsHandle_t ulSettingsHandle)
    {
        return run(ulSettingsHandle,
            [this](auto obj) {
            auto iter = std::find(_listSettings.begin(), _listSettings.end(), obj);
            assert(iter != _listSettings.end());
            _listSettings.erase(iter);
            return Error_None;
        });
    }

    EMCPError CMCPSettings::Manager::SetSettingsUDP(uint16_t port,
        MCPSettingsHandle_t ulSettingsHandle)
    {
        return run(ulSettingsHandle, 
            [&](auto obj) {
            return obj->setUdp(port);
        });
    }

    EMCPError CMCPSettings::Manager::SetSettingsTCP(const char * serverIp, uint16_t serverPort,
        MCPSettingsHandle_t ulSettingsHandle )
    {
        return run(ulSettingsHandle, 
            [&](auto obj) {
            return obj->setTcp(serverIp,
                serverPort);
        });
    }

    EMCPError CMCPSettings::Manager::SetSettingsBvhRotation(EMCPBvhRotation bvhRotation,
        MCPSettingsHandle_t ulSettingsHandle)
    {
        return run(ulSettingsHandle, 
            [&](auto obj) {
            return obj->setBvhRotation(bvhRotation);
        });
    }

    EMCPError CMCPSettings::Manager::SetSettingsBvhTransformation(EMCPBvhTransformation bvhTransformation,
        MCPSettingsHandle_t ulSettingsHandle)
    {
        return run(ulSettingsHandle, 
            [&](auto obj) {
            return obj->setBvhTransformation(bvhTransformation);
        });
    }

    EMCPError CMCPSettings::Manager::SetSettingsBvhData(EMCPBvhData bvhData,
        MCPSettingsHandle_t ulSettingsHandle)
    {
        if (bvhData != BvhDataType_String) {
            return run(ulSettingsHandle,
                [&](auto obj) {
                return obj->setBvhData(bvhData);
            });
        }
        else {
            return Error_NotSupported;
        }
    }

    EMCPError CMCPSettings::Manager::SetSettingsUDPServer(const char* serverIp, uint16_t serverPort,
        MCPSettingsHandle_t ulSettingsHandle) 
    {
        return run(ulSettingsHandle, 
            [&](auto obj) {
                return obj->setUdpServer(serverIp, serverPort);
            });
    }
    EMCPError CMCPSettings::Manager::SetSettingsUDPEx(
        const char* localIp, uint16_t localPort,
        MCPSettingsHandle_t ulSettingsHandle) {
      return run(ulSettingsHandle, [&](auto obj) {
        return obj->setUdp(localIp, localPort);
      });
    }

    EMCPError CMCPSettings::Manager::SetSettingsCalcData(MCPSettingsHandle_t ulSettingsHandle) 
    {
        return run(ulSettingsHandle, 
            [&](auto obj) {
            return obj->setCalcData();
        });
    }
}