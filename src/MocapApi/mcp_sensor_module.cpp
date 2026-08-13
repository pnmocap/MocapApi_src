#include "mcp_sensor_module.h"

#include "json_message.hpp"
#include "mcp_alice_data.h"
#include "debug.h"
#include "mcp_joint.h"

namespace MocapApi {

CMCPSensorModule::Manager::Manager() {}

CMCPSensorModule::Manager::~Manager() {}

CMCPSensorModule::Manager* CMCPSensorModule::Manager::get() {
  static Manager sInstance;
  MocapApi::alice::Manager::get();

  return &sInstance;
}

EMCPError CMCPSensorModule::Manager::GetSensorModulePosture(
    float* x, float* y, float* z, float* w,
    MCPSensorModuleHandle_t sensorModuleHandle) {
  auto ret = run(sensorModuleHandle,
                 [&](auto obj) { return obj->getPosture(x, y, z, w); });

  if (ret == Error_InvalidHandle) {
    ret =
        MocapApi::alice::Manager::get()->getImuStore()->GetSensorModulePosture(
            x, y, z, w, sensorModuleHandle);
  }

  return ret;
}

EMCPError CMCPSensorModule::Manager::GetSensorModuleAngularVelocity(
    float* x, float* y, float* z, MCPSensorModuleHandle_t sensorModuleHandle) {
  auto ret = run(sensorModuleHandle,
                 [&](auto obj) { return obj->getAngularVelocity(x, y, z); });

  if (ret == Error_InvalidHandle) {
    ret = MocapApi::alice::Manager::get()
              ->getImuStore()
              ->GetSensorModuleAngularVelocity(x, y, z, sensorModuleHandle);
  }

  return ret;
}

EMCPError CMCPSensorModule::Manager::GetSensorModuleAcceleratedVelocity(
    float* x, float* y, float* z, MCPSensorModuleHandle_t sensorModuleHandle) {
  auto ret = run(sensorModuleHandle, [&](auto obj) {
    return obj->getAcceleratedVelocity(x, y, z);
  });

  if (ret == Error_InvalidHandle) {
    ret = MocapApi::alice::Manager::get()
              ->getImuStore()
              ->GetSensorModuleAcceleratedVelocity(x, y, z, sensorModuleHandle);
  }

  return ret;
}

EMCPError CMCPSensorModule::Manager::GetSensorModuleId(
    uint32_t* id, MCPSensorModuleHandle_t sensorModuleHandle) {
  auto ret = run(sensorModuleHandle, [&](auto obj) { return obj->getId(id); });

  if (ret == Error_InvalidHandle) {
    ret = MocapApi::alice::Manager::get()->getImuStore()->GetSensorModuleId(
        id, sensorModuleHandle);
  }

  return ret;
}

EMCPError CMCPSensorModule::Manager::GetSensorModuleCompassValue(
    float* x, float* y, float* z, MCPSensorModuleHandle_t sensorModuleHandle) {
  auto ret = run(sensorModuleHandle,
                 [&](auto obj) { return obj->getCompassValue(x, y, z); });

  if (ret == Error_InvalidHandle) {
    ret = MocapApi::alice::Manager::get()
              ->getImuStore()
              ->GetSensorModuleCompassValue(x, y, z, sensorModuleHandle);
  }

  return ret;
}

EMCPError CMCPSensorModule::Manager::GetSensorModuleTemperature(
    float* temperature, MCPSensorModuleHandle_t sensorModuleHandle) {
  auto ret = run(sensorModuleHandle,
                 [&](auto obj) { return obj->getTemperature(temperature); });

  if (ret == Error_InvalidHandle) {
    ret = MocapApi::alice::Manager::get()
              ->getImuStore()
              ->GetSensorModuleTemperature(temperature, sensorModuleHandle);
  }

  return ret;
}

EMCPError CMCPSensorModule::Manager::GetSensorModulePostureTimeCode(
    uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* frame,
    uint32_t* rate, MCPSensorModuleHandle_t sensorModuleHandle) {
  return run(sensorModuleHandle, [&](auto obj) {
    return obj->getPostureTimeCode(hour, minute, second, frame, rate);
  });
}
EMCPError CMCPSensorModule::Manager::GetSensorModuleBoundBone(
    EMCPJointTag* bone, MCPSensorModuleHandle_t sensorModuleHandle) {
  return run(sensorModuleHandle,
             [bone](auto obj) { return obj->getBoundBone(bone); });
}
EMCPError CMCPSensorModule::Manager::GetSensorModulePostureTime(
    uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* millisecond,
    MCPSensorModuleHandle_t sensorModuleHandle) {
  return run(sensorModuleHandle, [&](auto obj) {
    return obj->getPostureTime(hour, minute, second, millisecond);
  });
}

EMCPError CMCPSensorModule::Manager::GetSensorModuleMagEnvValue(
    EMCPMagEnv* pMagEnvValue, MCPSensorModuleHandle_t sensorModuleHandle) {
  return run(sensorModuleHandle, [pMagEnvValue](auto obj) {
    return obj->getMagEnvValue(pMagEnvValue);
  });
};
EMCPError CMCPSensorModule::Manager::GetSesnorModulePacketRate(
    float* pRate, MCPSensorModuleHandle_t sensorModuleHandle) {
  return run(sensorModuleHandle,
             [pRate](auto obj) { return obj->getPacketRate(pRate); });
};
EMCPError CMCPSensorModule::Manager::GetSensorModuleSerialNumber(
    const char** serialNumber, MCPSensorModuleHandle_t sensorModuleHandle) {
  return run(sensorModuleHandle, [serialNumber](auto obj) {
    return obj->serialNumber(serialNumber);
  });
}
EMCPError CMCPSensorModule::Manager::GetSensorModuleFirmwareVersionString(
    const char** firmwareVersion, MCPSensorModuleHandle_t sensorModuleHandle) {
  return run(sensorModuleHandle, [firmwareVersion](auto obj) {
    return obj->firmwareVersionString(firmwareVersion);
  });
}
EMCPError CMCPSensorModule::Manager::GetSensorModuleFirmwareVersion(
    uint32_t* major, uint32_t* minor, uint32_t* revision, uint32_t* build,
    MCPSensorModuleHandle_t sensorModuleHandle) {
  return run(sensorModuleHandle, [major, minor, revision, build](auto obj) {
    return obj->firmwareVersion(major, minor, revision, build);
  });
}
struct CMCPSensorModule::SensorModule {
  SensorModule(const std::shared_ptr<const nlohmann::json> json_)
      : _json(json_) {}
  ~SensorModule() {}

  EMCPError serialNumber(const char** serialNumber) {
    if (nullptr == serialNumber) {
      return Error_InvalidParameter;
    }
    if (nullptr == _serialNumber) {
      if (nullptr == _json) {
        return Error_NoneMessage;
      }
      auto iter = _json->find("SerialNumber");
      if (iter == _json->end()) {
        return Error_NoneMessage;
      }
      _serialNumber = std::make_unique<std::string>(iter->get<std::string>());
    }
    *serialNumber = _serialNumber->data();
    return Error_None;
  }
  EMCPError firmwareVersionString(const char** firmwareVersion) {
    if (nullptr == firmwareVersion) {
      return Error_InvalidParameter;
    }
    if (nullptr == _firmwareVersionString) {
      if (nullptr == _json) {
        return Error_NoneMessage;
      }
      auto iter = _json->find("Version");
      if (iter == _json->end()) {
        return Error_NoneMessage;
      }
      _firmwareVersionString =
          std::make_unique<std::string>(iter->get<std::string>());
    }
    *firmwareVersion = _firmwareVersionString->data();
    return Error_None;
  }
  EMCPError firmwareVersion(uint32_t* major, uint32_t* minor,
                            uint32_t* revision, uint32_t* build) {
    const char* fmv = nullptr;
    auto err = firmwareVersionString(&fmv);
    if (err != Error_None) {
      return err;
    }
    if (nullptr == _firmwareVersion) {
      auto firmwareVersion_ = std::make_unique<std::array<uint32_t, 4>>();
      std::size_t index = 0;
      while (index < firmwareVersion_->size()) {
        char* endp = nullptr;
        (*firmwareVersion_)[index] = std::strtoul(fmv, &endp, 10);
        assert(fmv != endp);
        ++index;
        fmv = endp+1;
      }
      _firmwareVersion = std::move(firmwareVersion_);
    }
    if (nullptr != major) {
      *major = (*_firmwareVersion)[0];
    }
    if (nullptr != minor) {
      *minor = (*_firmwareVersion)[1];
    }
    if (nullptr != revision) {
      *revision = (*_firmwareVersion)[2];
    }
    if (nullptr != build) {
      *build = (*_firmwareVersion)[3];
    }
    return Error_None;
  }

  EMCPError bone(EMCPJointTag* joint) {
    if (nullptr == joint) {
      return Error_InvalidParameter;
    }
    if (nullptr == _bone) {
      if (nullptr == _json) {
        return Error_NoneMessage;
      }
      auto iter = _json->find("Bone");
      if (iter == _json->end()) {
        return Error_NoneMessage;
      }
      auto bi = CMCPJoint::fromStudio(iter->get<uint32_t>());
      assert(bi > JointTag_Invalid && bi < JointTag_JointsCount);
      _bone = std::make_unique<EMCPJointTag>(static_cast<EMCPJointTag>(bi));
    }
    *joint = *_bone;
    return Error_None;
  }
  EMCPError id(uint32_t* id) {
    if (nullptr == id) {
      return Error_InvalidParameter;
    }
    if (nullptr == _id) {
      if (nullptr == _json) {
        return Error_NoneMessage;
      }
      auto iter = _json->find("Id");
      if (iter == _json->end()) {
        return Error_NoneMessage;
      }
      auto ii = iter->get<uint32_t>();
      _id = std::make_unique<uint32_t>(ii);
    }
    *id = *_id;
    return Error_None;
  }

  void updateStatus(const nlohmann::json& msg) {
    if (auto iter = msg.find("PacketRate"); iter != msg.end()) {
      _packetRate = std::make_unique<float>(iter->get<float>());
    }
    if (auto iter = msg.find("MagQuality"); iter != msg.end()) {
      _magEnv = std::make_unique<EMCPMagEnv>(
          static_cast<EMCPMagEnv>(iter->get<int>()));
    }
  }

  EMCPError magEnvValue(EMCPMagEnv* pMagEnvValue) {
    if (nullptr == _magEnv) {
      return Error_NoneMessage;
    }
    if (nullptr == pMagEnvValue) {
      return Error_InvalidParameter;
    }
    *pMagEnvValue = *_magEnv;
    return Error_None;
  }
  EMCPError packetRate(float* pRate) {
    if (nullptr == _packetRate) {
      return Error_NoneMessage;
    }
    if (nullptr == pRate) {
      return Error_InvalidParameter;
    }
    *pRate = *_packetRate;
    return Error_None;
  }

  const std::shared_ptr<const nlohmann::json> _json;

  std::unique_ptr<std::string> _serialNumber;
  std::unique_ptr<std::string> _firmwareVersionString;
  std::unique_ptr<std::array<uint32_t, 4>> _firmwareVersion;
  std::unique_ptr<EMCPJointTag> _bone;
  std::unique_ptr<uint32_t> _id;
  std::unique_ptr<float> _packetRate;
  std::unique_ptr<EMCPMagEnv> _magEnv;

  SensorModule(const SensorModule& other) = delete;
  SensorModule& operator=(const SensorModule& other) = delete;
  SensorModule(SensorModule&& other) = delete;
  SensorModule& operator=(SensorModule&& other) = delete;
};
CMCPSensorModule::CMCPSensorModule(const JSON_MESSAGE& msg)
    : _data(std::make_unique<SensorModule>(msg._json)) {}
CMCPSensorModule::CMCPSensorModule() : _handle(0), _package(), _iterator() {}

CMCPSensorModule::~CMCPSensorModule() {}

EMCPError CMCPSensorModule::getPosture(float* x, float* y, float* z, float* w) {
  if (nullptr != _package) {
    if (_package->test(calc::Package::kSensorModulePosture)) {
      _iterator.getSensorModulePosture(x, y, z, w);
      return Error_None;
    } else {
      return Error_NoneMessage;
    }
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPSensorModule::getAngularVelocity(float* x, float* y, float* z) {
  if (nullptr != _package) {
    if (_package->test(calc::Package::kSensorModuleAngularVelocity)) {
      _iterator.getSensorModuleAngularVelocity(x, y, z);
      return Error_None;
    } else {
      return Error_NoneMessage;
    }
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPSensorModule::getAcceleratedVelocity(float* x, float* y,
                                                   float* z) {
  if (nullptr != _package) {
    if (_package->test(calc::Package::kSensorModuleAcceleratedVelocity)) {
      _iterator.getSensorModuleAcceleratedVelocity(x, y, z);
      return Error_None;
    } else {
      return Error_NoneMessage;
    }
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPSensorModule::getId(uint32_t* id) {
  if (nullptr != _package) {
    if (_package->test(calc::Package::kPNLabSensorId)) {
      _iterator.getSensorId(id);
      return Error_None;
    } else {
      return Error_NoneMessage;
    }
  } else if (nullptr != _data) {
    return _data->id(id);
  } else {
    return Error_NoneMessage;
  }
}
EMCPError CMCPSensorModule::getBoundBone(EMCPJointTag* bone) {
  if (nullptr == _data) {
    return Error_NoneMessage;
  }
  return _data->bone(bone);
}

EMCPError CMCPSensorModule::getCompassValue(float* x, float* y, float* z) {
  if (nullptr != _package) {
    if (_package->test(calc::Package::kPNLabSensorMagnetism)) {
      _iterator.getSensorMagnetism(x, y, z);
      return Error_None;
    } else {
      return Error_NoneMessage;
    }
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPSensorModule::getPostureTime(uint32_t* hour, uint32_t* minute,
                                           uint32_t* second,
                                           uint32_t* millisecond) {
  if (nullptr != _package) {
    if (_package->test(calc::Package::kSysTimecode)) {
      _iterator.getPostureTime(hour, minute, second, millisecond);
      return Error_None;
    } else {
      return Error_NoneMessage;
    }
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPSensorModule::getPostureTimeCode(uint32_t* hour, uint32_t* minute,
                                               uint32_t* second,
                                               uint32_t* frame,
                                               uint32_t* rate) {
  if (nullptr != _package) {
    if (_package->test(calc::Package::kUniTimecode)) {
      _iterator.getPostureTimeCode(hour, minute, second, frame, rate);
      return Error_None;
    } else {
      return Error_NoneMessage;
    }
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPSensorModule::getTemperature(float* temperature) {
  if (nullptr != _package) {
    if (_package->test(calc::Package::kPNLabSensorTemperature)) {
      _iterator.getSensorTemperature(temperature);
      return Error_None;
    } else {
      return Error_NoneMessage;
    }
  } else {
    return Error_NoneMessage;
  }
}

void CMCPSensorModule::updatePosture(
    calc::Package::iterator iterator_,
    std::shared_ptr<const calc::Package> package_) {
  _package = package_;
  _iterator = iterator_;
}
void CMCPSensorModule::update(const nlohmann::json& msg) {
  if (nullptr == _data) {
    return;
  }
  _data->updateStatus(msg);
}
EMCPError CMCPSensorModule::serialNumber(const char** serialNumber) {
  if (nullptr == _data) {
    return Error_NoneMessage;
  }
  return _data->serialNumber(serialNumber);
}
EMCPError CMCPSensorModule::firmwareVersionString(
    const char** firmwareVersion) {
  if (nullptr == _data) {
    return Error_NoneMessage;
  }
  return _data->firmwareVersionString(firmwareVersion);
}
EMCPError CMCPSensorModule::firmwareVersion(uint32_t* major, uint32_t* minor,
                                            uint32_t* revision,
                                            uint32_t* build) {
  if (nullptr == _data) {
    return Error_NoneMessage;
  }
  return _data->firmwareVersion(major, minor, revision, build);
}

EMCPError CMCPSensorModule::getMagEnvValue(EMCPMagEnv* pMagEnvValue) {
  if (nullptr == _data) {
    return Error_NoneMessage;
  }
  return _data->magEnvValue(pMagEnvValue);
}

EMCPError CMCPSensorModule::getPacketRate(float* pRate) {
  if (nullptr == _data) {
    return Error_NoneMessage;
  }
  return _data->packetRate(pRate);
}
}  // namespace MocapApi