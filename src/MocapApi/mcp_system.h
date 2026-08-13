#include "MocapApi.h"
#include <memory>
#include "notify_handlers.h"
#include "handle_manager.hpp"
#include <unordered_map>
namespace MocapApi {
class CMCPSensorModule;
class CMCPSystem: public NotifyBase {
 public:
  CMCPSystem(std::unique_ptr<MocapApi::JSON_MESSAGE> message);
  ~CMCPSystem();

  EMCPError getMasterVersion(const char **);

  EMCPError getMasterSerialNumber(const char **);

  EMCPError getSensorModules(MCPSensorModuleHandle_t * pHandles, uint32_t* pLenOfHandles);
  EMCPError getMasterStatus(EMCPMasterStatus *masterStatus);

  bool update(std::shared_ptr<const nlohmann::json> obj);

  class Manager 
    : public IMCPSystem
    , public base::handle_manager<CMCPSystem, MCPSystemHandle_t>{
   public:
    static Manager * get();
    EMCPError GetMasterVersion(const char **, MocapApi::MCPSystemHandle_t)override final;
    EMCPError GetMasterSerialNumber(const char **, MocapApi::MCPSystemHandle_t)override final;
    EMCPError GetSensorModules(MCPSensorModuleHandle_t * pHandles, uint32_t* pLenOfHandles, MCPSystemHandle_t handle) override final;
    EMCPError GetMasterStatus(EMCPMasterStatus *masterStatus,
                              MCPSystemHandle_t handle) override final;
  };

  private:
  std::unique_ptr<std::string> _serialNumber;
  std::unique_ptr<std::string> _version;
  friend class base::handle_manager<CMCPSystem, MCPSystemHandle_t>;
  MCPSystemHandle_t _handle = 0;
  std::vector<std::shared_ptr<CMCPSensorModule>> _sensorModules;
  std::mutex _mutexLastUpdateTime;
  std::unique_ptr<std::chrono::steady_clock::time_point> _lastUpdateTime;

  std::shared_ptr<CMCPSensorModule> findSensorModule(uint32_t id);
};
}