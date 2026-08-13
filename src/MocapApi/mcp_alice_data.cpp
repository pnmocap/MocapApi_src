#include "mcp_alice_data.h"
using namespace MocapApi::alice;
using namespace MocapApi;

#define FIXED_EMIT(FuncName, ...)    return run(handle,\
[&](auto obj) {\
    return obj->FuncName(##__VA_ARGS__);\
})

#define TIME_AND_ITEM_LIST_EXPAND(ClassName) \
EMCPError ClassName::GetTimeStamp(uint64_t* timestamp){\
    *timestamp = _timestamp;\
    return Error_None;\
}\
EMCPError ClassName::GetCount(int32_t * count){\
    *count = _data.size();\
    return Error_None;\
}\
EMCPError ClassName::GetIndexList(int32_t * ptr, int32_t count){\
    if (ptr == nullptr || count > _data.size()) return Error_InvalidParameter;\
    int index = 0;\
    for (const auto& item : _data){\
        ptr[index++] = item.first;\
        if (index == count) break;\
    }\
    return Error_None;\
}

#pragma region //////////////////////////////////CMCPPWR//////////////////////////////////
uint64_t CMCPPWRReceiver::handle() {
  if ( _handle == 0 ) {
    _handle = Manager::get()->getPWRStore()->registerBatch(shared_from_this());
  }

  return _handle;
}

void CMCPPWRReceiver::operator()(std::shared_ptr<MocapCacheNecessary> alice_) {
  auto upgrade = std::dynamic_pointer_cast<TrackerPackage>(alice_);
  if ( upgrade ) {
    Manager::get()->getAliceDataBus()->updateStore(&upgrade->_record, upgrade->_timestamp);
  }
}

#pragma endregion

#pragma region //////////////////////////////////CMCPIMU//////////////////////////////////
uint64_t CMCPIMUReceiver::handle() {
  if ( _handle == 0 ) {
    _handle = Manager::get()->getImuStore()->registerBatch(shared_from_this());
  }

  return _handle;
}

void CMCPIMUReceiver::operator()(std::shared_ptr<MocapCacheNecessary> alice_) {
  auto upgrade = std::dynamic_pointer_cast<ImuPackage>(alice_);
  if ( upgrade ) {
    Manager::get()->getAliceDataBus()->updateStore(&upgrade->_record, upgrade->_timestamp);
  }
}
#pragma endregion

#pragma region /////////////////////////////////CMCPMarker/////////////////////////////////

uint64_t CMCPMarkerReceiver::handle() {
  if ( _handle == 0 ) {
    _handle = Manager::get()->getMarkerStore()->registerBatch(shared_from_this());
  }

  return _handle;
}

void CMCPMarkerReceiver::operator()(std::shared_ptr<MocapCacheNecessary> alice_) {
  auto upgrade = std::dynamic_pointer_cast<MarkerPackage>(alice_);
  if ( upgrade ) {
    Manager::get()->getAliceDataBus()->updateStore(&upgrade->_record, upgrade->_timestamp);
  }
}
#pragma endregion

#pragma region ///////////////////////////////CMCPRigidbody///////////////////////////////

uint64_t CMCPRigidbodyReceiver::handle() {
  if ( _handle == 0 ) {
    _handle = Manager::get()->getRigidbodyStore()->registerBatch(shared_from_this());
  }

  return _handle;
}

void CMCPRigidbodyReceiver::operator()(std::shared_ptr<MocapCacheNecessary> alice_) {
  auto upgrade = std::dynamic_pointer_cast<RigidbodyPackage>(alice_);
  if ( upgrade ) {
    Manager::get()->getAliceDataBus()->updateStore(&upgrade->_record, upgrade->_timestamp);
  }
}
#pragma endregion

EMCPError IMUDataStore::GetSensorModulePosture(float * x, float * y, float * z, float * w, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Manager::get()->getAliceDataBus()->GetSensorQuat(x, y, z, w, sensorModuleHandle);
}

EMCPError IMUDataStore::GetSensorModuleAngularVelocity(float * x, float * y, float * z, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Manager::get()->getAliceDataBus()->GetSensorAngularVelocity(x, y, z, sensorModuleHandle);
}

EMCPError IMUDataStore::GetSensorModuleAcceleratedVelocity(float * x, float * y, float * z, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Manager::get()->getAliceDataBus()->GetSensorAcceleratedVelocity(x, y, z, sensorModuleHandle);
}

EMCPError IMUDataStore::GetSensorModuleId(uint32_t * id, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Manager::get()->getAliceDataBus()->GetSensorModuleId(id, sensorModuleHandle);
}

EMCPError IMUDataStore::GetSensorModuleCompassValue(float * x, float * y, float * z, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}

EMCPError IMUDataStore::GetSensorModuleTemperature(float * temperature, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}

EMCPError IMUDataStore::GetSensorModulePostureTimeCode(
  uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate,
  MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}
EMCPError IMUDataStore::GetSensorModulePostureTime(
  uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond,
  MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}
EMCPError IMUDataStore::GetSensorModuleBoundBone(EMCPJointTag * bone, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}
EMCPError IMUDataStore::GetSensorModuleMagEnvValue(
    EMCPMagEnv* pMagEnvValue, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}
EMCPError IMUDataStore::GetSesnorModulePacketRate(
    float* pRate, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}
EMCPError IMUDataStore::GetSensorModuleSerialNumber(
    const char** serialNumber, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}
EMCPError IMUDataStore::GetSensorModuleFirmwareVersionString(
    const char** firmwareVersion, MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}
EMCPError IMUDataStore::GetSensorModuleFirmwareVersion(
    uint32_t* major, uint32_t* minor, uint32_t* revision, uint32_t* build,
    MCPSensorModuleHandle_t sensorModuleHandle) {
  return Error_NotSupported;
}

uint64_t IMUDataStore::registerBatch(std::weak_ptr<CMCPIMUReceiver> batch) {
  return insert(batch);
}

uint64_t MarkerDataStore::registerBatch(std::weak_ptr<CMCPMarkerReceiver> batch) {
  return insert(batch);
}

uint64_t RigidbodyDataStore::registerBatch(std::weak_ptr<CMCPRigidbodyReceiver> batch) {
  return insert(batch);
}

uint64_t PWRDataStore::registerBatch(std::weak_ptr<CMCPPWRReceiver> batch) {
  return insert(batch);
}

EMCPError MarkerDataStore::GetMarkerPosition(float * x, float * y, float * z, MCPMarkerHandle_t handle) {
  return Manager::get()->getAliceDataBus()->GetMarkerPosition(x, y, z, handle);
}

EMCPError RigidbodyDataStore::GetRigidBodyAxisAngle(float * x, float * y, float * z, float * angle, MCPRigidBodyHandle_t ulRigidBodyHandle) {
  return Manager::get()->getAliceDataBus()->GetRigidBodyAxisAngle(x, y, z, angle, ulRigidBodyHandle);
}

EMCPError RigidbodyDataStore::GetRigidBodyRotation(float * x, float * y, float * z, float * w, MCPRigidBodyHandle_t ulRigidBodyHandle) {
  return Manager::get()->getAliceDataBus()->GetRigidBodyRotation(x, y, z, w, ulRigidBodyHandle);
}

EMCPError RigidbodyDataStore::GetRigidBodyPosition(float * x, float * y, float * z, MCPRigidBodyHandle_t ulRigidBodyHandle) {
  return Manager::get()->getAliceDataBus()->GetRigidBodyPosition(x, y, z, ulRigidBodyHandle);
}

EMCPError RigidbodyDataStore::GetRigidBodyStatus(int * status, MCPRigidBodyHandle_t ulRigidBodyHandle) {
  return Error_NotSupported;
}

EMCPError RigidbodyDataStore::GetRigidBodyId(int * id, MCPRigidBodyHandle_t ulRigidBodyHandle) {
  return Manager::get()->getAliceDataBus()->GetRigidBodyId(id, ulRigidBodyHandle);
}

EMCPError RigidbodyDataStore::GetRigidBodyJointTag(EMCPJointTag * jointTag_, MCPRigidBodyHandle_t ulRigidBodyHandle) {
  return Error_NotSupported;
}

EMCPError RigidbodyDataStore::GetRigidBodyType(uint32_t* type, MCPRigidBodyHandle_t ulRigidBodyHandle) {
  return Manager::get()->getAliceDataBus()->GetRigidBodyType(type, ulRigidBodyHandle);
}

EMCPError RigidbodyDataStore::GetRigidBodyName(const char** name, MCPRigidBodyHandle_t ulRigidBodyHandle) {
  return Manager::get()->getAliceDataBus()->GetRigidBodyName(name, ulRigidBodyHandle);
}

EMCPError PWRDataStore::GetPWRId(uint32_t * id, MCPPWRHandle_t handle) {
  return Manager::get()->getAliceDataBus()->GetPWRId(id, handle);
}

EMCPError PWRDataStore::GetPWRPosition(float * x, float * y, float * z, MCPPWRHandle_t handle) {
  return Manager::get()->getAliceDataBus()->GetPWRPosition(x, y, z, handle);
}

EMCPError PWRDataStore::GetPWRQuaternion(float * x, float * y, float * z, float * w, MCPPWRHandle_t handle) {
  return Manager::get()->getAliceDataBus()->GetPWRQuaternion(x, y, z, w, handle);
}

EMCPError PWRDataStore::GetPWRStatus(int * status, MCPPWRHandle_t handle) {
  return Manager::get()->getAliceDataBus()->GetPWRStatus(status, handle);
}

Manager * Manager::get() {
  static Manager sManager;
  return &sManager;
}

EMCPError AliceDataBus::GetSensorModuleList(MCPSensorModuleHandle_t * pHandles, uint32_t * nHandles) {
  return GetItemList(DataType::Sensor, pHandles, nHandles);
}

EMCPError AliceDataBus::GetSensorModuleTimestamp(uint64_t * timestamp) {
  if ( timestamp == nullptr ) return Error_InvalidParameter;
  *timestamp = _sensor_timestamp;

  return Error_None;
}

void AliceDataBus::SyncDataAndHandleRecord(DataType type) {
  switch ( type ) {
  case DataType::Sensor:
    _sensor_handles.clear();
    for ( auto itor = _sensor.begin(); itor != _sensor.end(); ++itor ) {
      _sensor_handles.push_back(SensorHandleShadow | itor->first);
    }
    break;
  case DataType::Marker:
    _marker_handles.clear();
    for ( auto itor = _markers.begin(); itor != _markers.end(); ++itor ) {
      _marker_handles.push_back(MarkerHandleShadow | itor->first);
    }
    break;
  case DataType::RigidBody:
    _rigidbody_handles.clear();
    for ( auto itor = _rigidbody.begin(); itor != _rigidbody.end(); ++itor ) {
      _rigidbody_handles.push_back(RigidbodyHandleShadow | itor->first);
    }
    break;
  case DataType::PWR:
    _pwr_handles.clear();
    for ( auto itor = _pwr.begin(); itor != _pwr.end(); ++itor ) {
      _pwr_handles.push_back(PWRHandleShadow | itor->first);
    }
    break;
  default:
    break;
  }
}

EMCPError AliceDataBus::GetSensorModuleId(uint32_t * id, MCPSensorModuleHandle_t handle) {
  if ( handle & SensorHandleShadow ) {
    auto itor = _sensor.find(handle & (~SensorHandleShadow));
    if ( itor != _sensor.end() ) {
      *id = itor->first;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetSensorQuat(float * x, float * y, float * z, float * w, MCPSensorModuleHandle_t handle) {
  if ( handle & SensorHandleShadow ) {
    auto itor = _sensor.find(handle & (~SensorHandleShadow));
    if ( itor != _sensor.end() ) {
      *x = itor->second.quat[1];
      *y = itor->second.quat[2];
      *z = itor->second.quat[3];
      *w = itor->second.quat[0];
      return Error_None;
    }
  }
  return Error_InvalidHandle;
}

MocapApi::EMCPError AliceDataBus::GetSensorAngularVelocity(float * x, float * y, float * z, MCPSensorModuleHandle_t handle) {
  if ( handle & SensorHandleShadow ) {
    auto itor = _sensor.find(handle & (~SensorHandleShadow));
    if ( itor != _sensor.end() ) {
      *x = itor->second.rotation.x;
      *y = itor->second.rotation.y;
      *z = itor->second.rotation.z;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetSensorAcceleratedVelocity(float * x, float * y, float * z, MCPSensorModuleHandle_t handle) {
  if ( handle & SensorHandleShadow ) {
    auto itor = _sensor.find(handle & (~SensorHandleShadow));
    if ( itor != _sensor.end() ) {
      *x = itor->second.pos.x;
      *y = itor->second.pos.y;
      *z = itor->second.pos.z;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetMarkerList(MCPMarkerHandle_t * pHandles, uint32_t * nHandles) {
  return GetItemList(DataType::Marker, pHandles, nHandles);
}

EMCPError AliceDataBus::GetMarkerTimestamp(uint64_t * timestamp) {
  if ( timestamp == nullptr ) return Error_InvalidParameter;
  *timestamp = _marker_timestamp;

  return Error_None;
}

EMCPError AliceDataBus::GetRigidBodyList(MCPRigidBodyHandle_t * pHandles, uint32_t * nHandles) {
  return GetItemList(DataType::RigidBody, pHandles, nHandles);
}

EMCPError AliceDataBus::GetRigidBodyTimestamp(uint64_t * timestamp) {
  if ( timestamp == nullptr ) return Error_InvalidParameter;
  *timestamp = _rigidbody_timestamp;

  return Error_None;
}

EMCPError AliceDataBus::GetPWRList(MCPPWRHandle_t * pHandles, uint32_t * nHandles) {
  return GetItemList(DataType::PWR, pHandles, nHandles);
}

EMCPError AliceDataBus::GetPWRTimestamp(uint64_t * timestamp) {
  if ( timestamp == nullptr ) return Error_InvalidParameter;
  *timestamp = _pwr_timestamp;

  return Error_None;
}

EMCPError AliceDataBus::GetItemList(DataType type, uint64_t * firstPtr, uint32_t * count) {
  std::vector<uint64_t> * dictPtr = nullptr;

  switch ( type ) {
  case DataType::Sensor:
    dictPtr = &_sensor_handles;
    break;
  case DataType::Marker:
    dictPtr = &_marker_handles;
    break;
  case DataType::RigidBody:
    dictPtr = &_rigidbody_handles;
    break;
  case DataType::PWR:
    dictPtr = &_pwr_handles;
    break;
  default:
    return EMCPError::Error_NotSupported;
  }

  if ( firstPtr == nullptr ) {
    *count = dictPtr->size();
  } else {
    if ( *count < 0 || *count > dictPtr->size() ) return Error_InvalidParameter;

    for ( size_t i = 0; i < *count; ++i ) {
      firstPtr[i] = dictPtr->at(i);
    }
  }

  return EMCPError::Error_None;
}

EMCPError AliceDataBus::GetMarkerPosition(float * x, float * y, float * z, MCPMarkerHandle_t handle) {
  if ( handle & MarkerHandleShadow ) {
    auto itor = _markers.find(handle & (~MarkerHandleShadow));
    if ( itor != _markers.end() ) {
      *x = itor->second.pos.x;
      *y = itor->second.pos.y;
      *z = itor->second.pos.z;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetRigidBodyId(int * id, MCPRigidBodyHandle_t handle) {
  if ( handle & RigidbodyHandleShadow ) {
    auto itor = _rigidbody.find(handle & (~RigidbodyHandleShadow));
    if ( itor != _rigidbody.end() ) {
      *id = itor->first;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetRigidBodyRotation(float * x, float * y, float * z, float * w, MCPRigidBodyHandle_t handle) {
  if ( handle & RigidbodyHandleShadow ) {
    auto itor = _rigidbody.find(handle & (~RigidbodyHandleShadow));
    if ( itor != _rigidbody.end() ) {
      *x = itor->second.quat[1];
      *y = itor->second.quat[2];
      *z = itor->second.quat[3];
      *w = itor->second.quat[0];
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetRigidBodyPosition(float * x, float * y, float * z, MCPRigidBodyHandle_t handle) {
  if ( handle & RigidbodyHandleShadow ) {
    auto itor = _rigidbody.find(handle & (~RigidbodyHandleShadow));
    if ( itor != _rigidbody.end() ) {
      *x = itor->second.pos.x;
      *y = itor->second.pos.y;
      *z = itor->second.pos.z;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetRigidBodyAxisAngle(float * x, float * y, float * z, float * angle, MCPRigidBodyHandle_t handle) {
  if ( handle & RigidbodyHandleShadow ) {
    auto itor = _rigidbody.find(handle & (~RigidbodyHandleShadow));
    if ( itor != _rigidbody.end() ) {
      *angle = itor->second.axisAngle.angle;
      *x = itor->second.axisAngle.aixs[0];
      *y = itor->second.axisAngle.aixs[1];
      *z = itor->second.axisAngle.aixs[2];
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetRigidBodyType(uint32_t* type, MCPRigidBodyHandle_t handle) {
  if (type == nullptr) return Error_InvalidParameter;
  if (handle & RigidbodyHandleShadow) {
    auto itor = _rigidbody.find(handle & (~RigidbodyHandleShadow));
    if (itor != _rigidbody.end()) {
      if (itor->second.type == RigidBodyType_FromV1)
        return Error_NoneMessage;  // 数据来自 V1，无 type
      *type = itor->second.type;
      return Error_None;
    }
    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetRigidBodyName(const char** name, MCPRigidBodyHandle_t handle) {
  if (name == nullptr) return Error_InvalidParameter;
  if (handle & RigidbodyHandleShadow) {
    auto itor = _rigidbody.find(handle & (~RigidbodyHandleShadow));
    if (itor != _rigidbody.end()) {
      if (itor->second.type == RigidBodyType_FromV1)
        return Error_NoneMessage;  // 数据来自 V1，无 name
      *name = itor->second.name;
      return Error_None;
    }
    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

void AliceDataBus::updateStore(IMUDataRecord * data, uint64_t timestamp) {
  _sensor = std::move(*data);
  _sensor_timestamp = timestamp;
  SyncDataAndHandleRecord(DataType::Sensor);
}

void AliceDataBus::updateStore(TrackerDataRecord * data, uint64_t timestamp) {
  _pwr = std::move(*data);
  _pwr_timestamp = timestamp;
  SyncDataAndHandleRecord(DataType::PWR);
}

void AliceDataBus::updateStore(RigidbodyDataRecord * data, uint64_t timestamp) {
  _rigidbody = std::move(*data);
  _rigidbody_timestamp = timestamp;
  SyncDataAndHandleRecord(DataType::RigidBody);
}

void AliceDataBus::updateStore(MarkerDataRecord * data, uint64_t timestamp) {
  _markers = std::move(*data);
  _marker_timestamp = timestamp;
  SyncDataAndHandleRecord(DataType::Marker);
}

EMCPError AliceDataBus::GetPWRId(uint32_t * id, MCPPWRHandle_t handle) {
  if ( handle & PWRHandleShadow ) {
    auto itor = _pwr.find(handle & (~PWRHandleShadow));
    if ( itor != _pwr.end() ) {
      *id = itor->first;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetPWRPosition(float * x, float * y, float * z, MCPPWRHandle_t handle) {
  if ( handle & PWRHandleShadow ) {
    auto itor = _pwr.find(handle & (~PWRHandleShadow));
    if ( itor != _pwr.end() ) {
      *x = itor->second.pos.x;
      *y = itor->second.pos.y;
      *z = itor->second.pos.z;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetPWRQuaternion(float * x, float * y, float * z, float * w, MCPPWRHandle_t handle) {
  if ( handle & PWRHandleShadow ) {
    auto itor = _pwr.find(handle & (~PWRHandleShadow));
    if ( itor != _pwr.end() ) {
      *x = itor->second.quat[1];
      *y = itor->second.quat[2];
      *z = itor->second.quat[3];
      *w = itor->second.quat[0];
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}

EMCPError AliceDataBus::GetPWRStatus(int * status, MCPPWRHandle_t handle) {
  if ( handle & PWRHandleShadow ) {
    auto itor = _pwr.find(handle & (~PWRHandleShadow));
    if ( itor != _pwr.end() ) {
      *status = itor->second.status;
      return Error_None;
    }

    return Error_NoneMessage;
  }
  return Error_InvalidHandle;
}
