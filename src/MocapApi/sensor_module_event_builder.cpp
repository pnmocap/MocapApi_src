#include "sensor_module_event_builder.h"

#include "calc_package.h"
#include "event_poller.h"
#include "mcp_sensor_module.h"
using namespace MocapApi;

SensorModuleEventBuilder::SensorModuleEventBuilder()
    : _bvhPackage(nullptr), _calcPackage(nullptr), _trackerPackage(nullptr) {}

SensorModuleEventBuilder::~SensorModuleEventBuilder() {}

EMCPError SensorModuleEventBuilder::build(double dfTime,
                                          EVENT_CONTEXT& event_context) {
  if (nullptr == _calcPackage) {
    return Error_None;
    ;
  }
  if (!_calcPackage->fromPNL()) {
    return Error_None;
  }
  EMCPError err_ = Error_None;
  auto iter = _calcPackage->begin();
  while (iter != _calcPackage->end()) {
    if (event_context._size < event_context._reserved) {
      uint32_t id = 0;
      iter.getSensorId(&id);
      auto& smr = _mapSensorModules[id];
      if (nullptr == smr) {
        smr = std::make_shared<CMCPSensorModule>();
      }
      smr->updatePosture(iter, _calcPackage);
      event_context.pEvent[event_context._size].fTimestamp = dfTime;
      event_context.pEvent[event_context._size].eventType =
          MCPEvent_SensorModulesUpdated;
      event_context.pEvent[event_context._size]
          .eventData.sensorModuleData._sensorModuleHandle =
          CMCPSensorModule::Manager::get()->handle(smr);
      ++(event_context._size);
      ++iter;
    } else {
      err_ = Error_MoreEvent;
      break;
    }
  }
  return err_;
}

int SensorModuleEventBuilder::build(double dfTime, MCPEvent_t* pEvent,
                                    uint32_t evIndex, uint32_t unEvents) {
  if (nullptr == _calcPackage) {
    return 0;
  }
  if (!_calcPackage->fromPNL()) {
    return 0;
  }

  uint32_t bkEvIndex = evIndex;
  auto iter = _calcPackage->begin();
  while ((iter != _calcPackage->end()) && (evIndex < unEvents)) {
    uint32_t id = 0;
    iter.getSensorId(&id);
    auto& smr = _mapSensorModules[id];
    if (nullptr == smr) {
      smr = std::make_shared<CMCPSensorModule>();
    }
    smr->updatePosture(iter, _calcPackage);
    pEvent[evIndex].fTimestamp = dfTime;
    pEvent[evIndex].eventType = MCPEvent_SensorModulesUpdated;
    pEvent[evIndex].eventData.sensorModuleData._sensorModuleHandle =
        CMCPSensorModule::Manager::get()->handle(smr);
    ++evIndex;
    ++iter;
  }
  return evIndex - bkEvIndex;
}

void SensorModuleEventBuilder::operator()(
    std::shared_ptr<bvh::PackageBase> bvh_) {
  _bvhPackage = bvh_;
}

void SensorModuleEventBuilder::operator()(
    std::shared_ptr<const calc::Package> calc_) {
  _calcPackage = calc_;
}

void SensorModuleEventBuilder::operator()(
    std::shared_ptr<tracker::TrackerBase> tracker_) {
  _trackerPackage = tracker_;
}

void MocapApi::SensorModuleEventBuilder::operator()(
    std::shared_ptr<alice::MocapCacheNecessary> alice_) {
  return;
}
