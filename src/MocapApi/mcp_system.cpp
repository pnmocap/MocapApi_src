#include "mcp_system.h"

#include <cassert>

#include "debug.h"
#include "mcp_sensor_module.h"

namespace MocapApi {
CMCPSystem::CMCPSystem(std::unique_ptr<MocapApi::JSON_MESSAGE> message)
    : NotifyBase(Notify_SystemUpdated, std::move(message)),
      _lastUpdateTime(std::make_unique<std::chrono::steady_clock::time_point>(
          std::chrono::steady_clock::now())) {}
CMCPSystem::~CMCPSystem() {}

EMCPError CMCPSystem::getMasterVersion(const char** pstr) {
  assert(nullptr != pstr);
  if (nullptr != _version) {
    *pstr = _version->data();
    return Error_None;
  } else {
    auto& masterInfo = (*message()._json)["MasterInfo"];
    if (auto iterVersion = masterInfo.find("Version");
        iterVersion != masterInfo.end()) {
      _version =
          std::make_unique<std::string>(iterVersion.value().get<std::string>());
      *pstr = _version->data();
      return Error_None;
    }
    return Error_NoneMessage;
  }
}
bool CMCPSystem::update(std::shared_ptr<const nlohmann::json> obj) {
  std::unique_lock<std::mutex> lock(_mutexLastUpdateTime);
  _lastUpdateTime = std::make_unique<std::chrono::steady_clock::time_point>(
      std::chrono::steady_clock::now());
  lock.unlock();
  if ((*message()._json)["Index"] == (*obj)["Index"]) {
    return false;
  }
  if (auto iterMaster = obj->find("MasterInfo"); iterMaster != obj->end()) {
    auto msg = std::make_unique<MocapApi::JSON_MESSAGE>();
    msg->_json = obj;
    NotifyBase::update(std::move(msg));
    _sensorModules.clear();
    _serialNumber = nullptr;
    _version = nullptr;
  } else if (auto iterImmu = obj->find("Immus"); iterImmu != obj->end()) {
    if (!iterImmu->is_array()) {
      return false;
    }
    std::for_each(iterImmu->begin(), iterImmu->end(), [this](const auto& immu) {
      auto sm = findSensorModule(immu["Id"].template get<uint32_t>());
      if (nullptr != sm) {
        sm->update(immu);
      }
    });
  }
  return true;
}
std::shared_ptr<CMCPSensorModule> CMCPSystem::findSensorModule(uint32_t id) {
  auto iter = std::find_if(_sensorModules.begin(), _sensorModules.end(),
                           [id](auto obj) {
                             uint32_t tid;
                             if (obj->getId(&tid) == Error_None) {
                               return tid == id;
                             } else {
                               return false;
                             }
                           });
  if (iter != _sensorModules.end()) {
    return *iter;
  } else {
    return nullptr;
  }
}
EMCPError CMCPSystem::getMasterSerialNumber(const char** pstr) {
  assert(nullptr != pstr);
  if (nullptr != _serialNumber) {
    *pstr = _serialNumber->data();
    return Error_None;
  } else {
    auto& masterInfo = (*message()._json)["MasterInfo"];
    if (auto iterSerialNumber = masterInfo.find("SerialNumber");
        iterSerialNumber != masterInfo.end()) {
      _serialNumber = std::make_unique<std::string>(
          iterSerialNumber.value().get<std::string>());
      *pstr = _serialNumber->data();
      return Error_None;
    }
    return Error_NoneMessage;
  }
}
EMCPError CMCPSystem::getMasterStatus(EMCPMasterStatus* masterStatus) {
  if (nullptr == masterStatus) {
    return Error_InvalidParameter;
  }
  std::lock_guard<std::mutex> lock(_mutexLastUpdateTime);
  if (nullptr == _lastUpdateTime) {
    *masterStatus = MasterStatus_Offline;
    return Error_None;
  }
  if (std::chrono::duration_cast<
          std::chrono::duration<float, std::ratio<1, 1>>>(
          std::chrono::steady_clock::now() - *_lastUpdateTime)
          .count() > 3) {
    *masterStatus = MasterStatus_Offline;
  } else {
    *masterStatus = MasterStatus_Online;
  }
  return Error_None;
}
EMCPError CMCPSystem::getSensorModules(MCPSensorModuleHandle_t* pHandles,
                                       uint32_t* pLenOfHandles) {
  if (_sensorModules.empty()) {
    auto immusIter = message()._json->find("Immus");
    if (immusIter == message()._json->end()) {
      return Error_NoneMessage;
    }
    if (!immusIter->is_array()) {
      return Error_NoneMessage;
    }
    if (immusIter->empty()) {
      return Error_NoneMessage;
    }
    _sensorModules.reserve(immusIter->size());
    std::for_each(
        immusIter->begin(), immusIter->end(), [this](const auto& obj) {
          _sensorModules.push_back(std::make_shared<CMCPSensorModule>(
              JSON_MESSAGE(std::make_shared<nlohmann::json>(std::move(obj)))));
        });
  }
  if (nullptr == pHandles) {
    if (nullptr == pLenOfHandles) {
      return Error_InvalidParameter;
    } else {
      *pLenOfHandles = _sensorModules.size();
      return Error_None;
    }
  }
  if (nullptr == pLenOfHandles) {
    return Error_InvalidParameter;
  }
  for (int i = 0; i < *pLenOfHandles; ++i) {
    pHandles[i] = CMCPSensorModule::Manager::get()->handle(_sensorModules[i]);
  }
  if (*pLenOfHandles < _sensorModules.size()) {
    return Error_InsufficientBuffer;
  } else {
    *pLenOfHandles = _sensorModules.size();
    return Error_None;
  }
}

CMCPSystem::Manager* CMCPSystem::Manager::get() {
  static Manager kInstance;
  return &kInstance;
}
EMCPError CMCPSystem::Manager::GetMasterVersion(
    const char** pstr, MocapApi::MCPSystemHandle_t handle_) {
  return run(handle_, [&](auto obj) { return obj->getMasterVersion(pstr); });
}
EMCPError CMCPSystem::Manager::GetMasterSerialNumber(
    const char** pstr, MocapApi::MCPSystemHandle_t handle_) {
  return run(handle_,
             [&](auto obj) { return obj->getMasterSerialNumber(pstr); });
}
EMCPError CMCPSystem::Manager::GetSensorModules(
    MCPSensorModuleHandle_t* pHandles, uint32_t* pLenOfHandles,
    MCPSystemHandle_t handle) {
  return run(handle, [&](auto obj) {
    return obj->getSensorModules(pHandles, pLenOfHandles);
  });
}
EMCPError CMCPSystem::Manager::GetMasterStatus(EMCPMasterStatus* masterStatus,
                                               MCPSystemHandle_t handle) {
  return run(handle,
             [&](auto obj) { return obj->getMasterStatus(masterStatus); });
}
}  // namespace MocapApi