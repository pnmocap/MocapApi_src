#pragma once
#include <list>
#include <memory>
#include <string>

#include "MocapApi.h"
#include "handle_manager.hpp"

namespace MocapApi {

class CMCPSettings {
 public:
  CMCPSettings();

  ~CMCPSettings();

  class Manager
      : public IMCPSettings,
        public base::handle_manager<CMCPSettings, MCPSettingsHandle_t> {
   public:
    static Manager* get();

    EMCPError CreateSettings(MCPSettingsHandle_t* pSettingsHandle);

    EMCPError DestroySettings(MCPSettingsHandle_t ulSettingsHandle);

    EMCPError SetSettingsUDP(uint16_t port,
                             MCPSettingsHandle_t ulSettingsHandle);

    EMCPError SetSettingsTCP(const char* serverIp, uint16_t serverPort,
                             MCPSettingsHandle_t ulSettingsHandle);

    EMCPError SetSettingsBvhRotation(EMCPBvhRotation bvhRotation,
                                     MCPSettingsHandle_t ulSettingsHandle);

    EMCPError SetSettingsBvhTransformation(
        EMCPBvhTransformation bvhTransformation,
        MCPSettingsHandle_t ulSettingsHandle);

    EMCPError SetSettingsBvhData(EMCPBvhData bvhData,
                                 MCPSettingsHandle_t ulSettingsHandle);

    EMCPError SetSettingsCalcData(MCPSettingsHandle_t ulSettingsHandle);

    EMCPError SetSettingsUDPServer(const char* serverIp, uint16_t serverPort,
                                   MCPSettingsHandle_t ulSettingsHandle);

    EMCPError SetSettingsUDPEx(
        const char* localIp, uint16_t localPort,
        MCPSettingsHandle_t ulSettingsHandle);

    Manager(const Manager& other) = delete;

    Manager& operator=(const Manager& other) = delete;

    Manager(Manager&& other) = delete;

    Manager& operator=(Manager&& other) = delete;

   private:
    std::list<std::shared_ptr<CMCPSettings>> _listSettings;

   private:
    Manager();

    ~Manager();
  };

  struct BVH_SETTINGS {
    BVH_SETTINGS();
    EMCPBvhData _bvhData;
    EMCPBvhRotation _bvhRotation;
    EMCPBvhTransformation _bvhTransformation;
  };

  enum EDataType {
    kBvh,
    kCalc,
  };

  const BVH_SETTINGS& bvhSettings() const;

  BVH_SETTINGS& bvhSettings(EMCPError* error);

  EDataType dataType() const { return _dataType; }

  enum ESocketType {
    kInvalid,
    kUdp,
    kTcp,
  };

  ESocketType socketType() const { return _socketType; }

  uint16_t udpLocalPort() const { return _localPort; }

  std::string udpLocalIp() const { return _localIp; }

  uint16_t serverPort() const { return _serverPort; }

  const std::string& serverIp() const { return _serverIp; }

  bool check() const;

  CMCPSettings(const CMCPSettings& other) = delete;

  CMCPSettings& operator=(const CMCPSettings& other) = delete;

  CMCPSettings(CMCPSettings&& other) = delete;

  CMCPSettings& operator=(CMCPSettings&& other) = delete;

  std::string _serverIp;
  uint16_t _serverPort;

  std::unique_ptr<BVH_SETTINGS> _bvhSettings;

  EDataType _dataType;
  uint16_t _localPort;
  std::string _localIp;

  ESocketType _socketType;

  EMCPError setUdp(uint16_t port);

  EMCPError setUdp(const char* localIp, uint16_t port);

  EMCPError setUdpServer(const char* serverIp, uint16_t serverPort);

  EMCPError setTcp(const char* serverIp, uint16_t serverPort);

  EMCPError setBvhRotation(EMCPBvhRotation bvhRotation);

  EMCPError setBvhTransformation(EMCPBvhTransformation bvhTransformation);

  EMCPError setBvhData(EMCPBvhData bvhData);

  EMCPError setCalcData();
};
};  // namespace MocapApi