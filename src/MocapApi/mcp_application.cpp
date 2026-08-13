#include "mcp_application.h"

#include <algorithm>
#include <cassert>
#include <future>
#include <memory>

#include "bidirection.h"
#include "bvh_application.h"
#include "calc_types.h"
#include "debug.h"
#include "event_poller.h"
#include "mcp_command.h"
#include "mcp_system.h"
#include "notify_handlers.h"
#include "package_event_counter.h"
#include "sensor_module_event_builder.h"

namespace MocapApi {

namespace {
const uint32_t kPNLabAvatarIndex = 0xffffffff;
const uint32_t trackerIndex = 0xeeeeeeee;

void SendMessageCallBack(EMCPError error) {
  switch (error) {
    case MocapApi::Error_None:
      break;
    case MocapApi::Error_NoneMessage:
      assert(error == Error_NoneMessage);
      break;
    case MocapApi::Error_AddressInUse:
      assert(error == Error_AddressInUse);
      break;
    case MocapApi::Error_ServerNotReady:
      assert(error == Error_ServerNotReady);
      break;
    case MocapApi::Error_ClientNotReady:
      assert(error == Error_ClientNotReady);
      break;
    case MocapApi::Error_IncompleteCommand:
      assert(error == Error_ClientNotReady);
      break;
    case MocapApi::Error_UDP:
      assert(error == Error_UDP);
      break;
    case MocapApi::Error_TCP:
      assert(error == Error_UDP);
      break;
    default:
      break;
  }
}

}  // namespace

CMCPApplication::CMCPApplication()
    : _settings(),
      _renderSettings(std::make_shared<CMCPRenderSettings>()),
      _socket(),
      _bvhApplication(),
      _trackerApplication(),
      _configApplication(),
      _mapAvatar(),
      _bvhEuler2Quat(),
      _coordinateSystem(),
      _calcPackageParser(),
      _cacheEventsIsEnabled(false),
      _recvConfig(false),
      _sensorModuleEventBuilder(nullptr),
      _packageEventCounter(std::make_unique<PackageEventCounter>()) {
  nlohmann::json json_;
  json_["MessageReceiver"] = static_cast<int>(MessageReceiver::MR_Alice);
  json_["MessageType"] = static_cast<int>(MessageType::MT_ReqConfigSyn);
  std::string buffStr = json_.dump();
  MESSAGE mes;
  mes.bytesLength = buffStr.size();
  char *tmp = new char[60];
  int offset = 0;
  memcpy(tmp + offset, &mes.beginTag, sizeof(uint16_t));  // beginTag
  offset += sizeof(uint16_t);
  memcpy(tmp + offset, &mes.subTag, sizeof(uint16_t));  // subTag
  offset += sizeof(uint16_t);
  memcpy(tmp + offset, &mes.bytesLength, sizeof(uint32_t));  // bytesLength
  offset += sizeof(uint32_t);
  memcpy(tmp + offset, (char *)buffStr.c_str(), buffStr.size());  // bytes
  offset += buffStr.size();
  memcpy(tmp + offset, &mes.endTag, sizeof(uint16_t));  // endTag
  offset += sizeof(uint16_t);

  _configBuf.append(tmp, offset);

  delete tmp;
}

CMCPApplication::~CMCPApplication() {
  _socket.reset();
  _messagePort.reset();
  _bvhApplication.reset();
  _trackerApplication.reset();
  _configApplication.reset();
  _calcPackageParser.reset();
  _alicePackageParser.reset();
}

EMCPError CMCPApplication::setSettings(std::shared_ptr<CMCPSettings> settings) {
  _mapAvatar.clear();
  _bvhEuler2Quat = nullptr;
  _coordinateSystem = nullptr;

  _settings = settings;
  if (_settings->check()) {
    return Error_None;
  } else {
    return Error_InvalidParameter;
  }
}

EMCPError CMCPApplication::setRenderSettings(
    std::shared_ptr<CMCPRenderSettings> settings) {
  _mapAvatar.clear();
  _bvhEuler2Quat = nullptr;
  _coordinateSystem = nullptr;

  _renderSettings = settings;
  return Error_None;
}

EMCPError CMCPApplication::openSocket() {
  EMCPError err_ = Error_None;
  switch (_settings->socketType()) {
    case CMCPSettings::kUdp:
      if (_settings->udpLocalIp().empty()) {
        _socket->openUdp(_settings->udpLocalPort());
      } else {

        _socket->openUdp(_settings->udpLocalIp(), _settings->udpLocalPort());
      }
      if (!_settings->serverIp().empty()) {
        _socket->setUdpServer(_settings->serverIp(), _settings->serverPort());
      }
      break;
    case CMCPSettings::kTcp:
      _socket->openTcp(_settings->serverIp(), _settings->serverPort());
      break;
    default:
      // error [1/12/2022 Brian.Wang]
      assert(false);
      err_ = Error_NotSupported;
      break;
  }
  return err_;
}

EMCPError CMCPApplication::open() {
  _socket = std::make_shared<Socket>();
  _messagePort = std::make_shared<bidirection::MessagePort>(_socket);
  _jsonHandlers["Result"] = _messagePort;
  _jsonHandlers["Response"] = _messagePort;
  _jsonHandlers["Progress"] = _messagePort;
  _eventPollers.push_back(_messagePort);
  auto notifyHandler = std::make_shared<NotifyHandler>(this);
  _jsonHandlers["Notify"] = notifyHandler;
  _eventPollers.push_back(notifyHandler);

  _socket->setErrorCallback([this](EMCPError error) {
    std::lock_guard<std::mutex> lock(_errorMutex);
    _error = std::make_unique<EMCPError>(error);
  });
  switch (_settings->dataType()) {
    case CMCPSettings::kBvh:
      _bvhApplication = std::make_unique<bvh::PackageParser>(
          [this](auto package_) { cachePackage(package_); });
      _trackerApplication = std::make_unique<tracker::TrackerPackageParser>(
          [this](auto package_) { cachePackage(package_); });
      _configApplication = std::make_unique<tracker::ConfigPackageParser>(
          [this](auto package_) { cachePackage(package_); });

      _alicePackageParser = std::make_unique<alice::Parser>();
      _alicePackageParser->setIMUParseFinishedCallback(
          [this](auto package) { cachePackage(package); });
      _alicePackageParser->setRigidbodyParseFinishedCallback(
          [this](auto package) { cachePackage(package); });
      _alicePackageParser->setTrackerParseFinishedCallback(
          [this](auto package) { cachePackage(package); });
      _alicePackageParser->setMarkerParseFinishedCallback(
          [this](auto package) { cachePackage(package); });

      _socket->setDelegate(*this, &CMCPApplication::handleBvhData);
      break;
    case CMCPSettings::kCalc:
      _calcPackageParser = std::make_unique<calc::Parser>(
          [this](auto package_) { cachePackage(package_); });
      _socket->setDelegate(*this, &CMCPApplication::handleCalcData);
      break;
    default:
      _socket = nullptr;
      assert(false);
      return Error_NotSupported;
  }

  // Start dispatch thread: own uv::Loop + uv::Async for low-latency
  // cross-thread wakeup (OS-native eventfd/IOCP, no futex overhead).
  _dispatchCallable.app = this;
  auto initPromise = std::make_shared<std::promise<void>>();
  auto initFuture = initPromise->get_future();
  _dispatchThread = std::thread([this, initPromise] {
    _dispatchLoop       = std::make_unique<uv::Loop>();
    _dispatchDataAsync  = std::make_unique<uv::Async>();
    _dispatchCloseAsync = std::make_unique<uv::Async>();
    _dispatchLoop->init();
    _dispatchDataAsync->init(*_dispatchLoop, _dispatchCallable,
                             &DispatchCallable::onData);
    _dispatchCloseAsync->init(*_dispatchLoop, _dispatchCallable,
                              &DispatchCallable::onClose);
    initPromise->set_value();   // Handles ready; unblock open()
    _dispatchLoop->run();       // Runs until all handles closed
    _dispatchLoop->close();
    _dispatchLoop       = nullptr;
    _dispatchDataAsync  = nullptr;
    _dispatchCloseAsync = nullptr;
  });
  initFuture.wait();  // Guarantee handles are valid before returning

  return openSocket();
}

EMCPError CMCPApplication::close() {
  _jsonHandlers.clear();
  _eventPollers.clear();

  if (nullptr != _socket) {
    _socket->close();
  }

  // Stop dispatch thread: signal the close async on its own loop,
  // then join. The onClose callback closes all handles so uv_run returns.
  if (_dispatchThread.joinable()) {
    _dispatchCloseAsync->send();
    _dispatchThread.join();
  }

  std::unique_lock<std::shared_mutex> lockAvatarEventCache(
      _mutexAvatarEventCache);
  _mapPackageCache.clear();
  return Error_None;
}
ssize_t CMCPApplication::handleTrackerMessage(const Buffer &buf) {
  ssize_t sizeHandled = 0;
  assert(nullptr != _trackerApplication);
  sizeHandled = _trackerApplication->parse(buf);
  // use Socket send message [1/12/2022 Brian.Wang]
  // recv tracker data if doesn't recv config, request config syn per 90 frames
  if (!_recvConfig) {
    static int cnt = 0;
    if (cnt % 90 == 0) {
      _socket->postMessage(_configBuf, &SendMessageCallBack);
    }
    cnt++;
    if (cnt == 100000) {
      cnt = 0;
    }
  }
  return sizeHandled;
}

ssize_t CMCPApplication::handleBvhMessage(const Buffer &buf) {
  assert(nullptr != _bvhApplication);
  return _bvhApplication->parse(buf);
}

ssize_t CMCPApplication::handleBvhDataInternal(const Buffer &buf) {
  if (buf.size() > sizeof(bidirection::Message)) {
    ssize_t sizeHandled = 0;
    switch (static_cast<const bidirection::Message &>(buf)._beginTag) {
      case bvh::kBvh1Tag:
        sizeHandled = handleBvhMessage(buf);
        break;
      case tracker::kTracker1Tag:
        sizeHandled = handleTrackerMessage(buf);
        break;
      case bidirection::kBeginTag:
        sizeHandled = handleBidirectionMessage(buf);
        break;
      case ::alice::MocapBeginTag:
        sizeHandled = _alicePackageParser->unpack(buf);
        break;
      default:
        sizeHandled = 1;
        break;
    }
    return sizeHandled;
  } else {
    // Data not full [7/15/2022 brian.wang]
    return 0;
  }
}

ssize_t CMCPApplication::handleCalcMessage(const Buffer &buf) {
  assert(nullptr != _calcPackageParser);
  return _calcPackageParser->parseWithoutCache(buf);
}

ssize_t CMCPApplication::handleCalcDataInternal(const Buffer &buf) {
  if (buf.size() > sizeof(bidirection::Message)) {
    ssize_t sizeHandled = 0;
    switch (static_cast<const bidirection::Message &>(buf)._beginTag) {
      case calc::kCalcBeginTag:
        sizeHandled = handleCalcMessage(buf);
        break;
      case bidirection::kBeginTag:
        sizeHandled = handleBidirectionMessage(buf);
        break;
      default:
        sizeHandled = 1;
        break;
    }
    return sizeHandled;
  } else {
    // Data not full [7/15/2022 brian.wang]
    return 0;
  }
}

void CMCPApplication::handleBvhData(const Buffer &buf) {
  _recvBuffer.append(buf);
  std::size_t index = 0;
  while (index < _recvBuffer.size()) {
    auto sizeHandled = handleBvhDataInternal(_recvBuffer[index]);
    if (sizeHandled > 0) {
      index += sizeHandled;
    } else {
      break;
    }
  }
  _recvBuffer.removeLeft(index);
}

void CMCPApplication::handleCalcData(const Buffer &buf) {
  _recvBuffer.append(buf);
  std::size_t index = 0;
  while (index < _recvBuffer.size()) {
    auto sizeHandled = handleCalcDataInternal(_recvBuffer[index]);
    if (sizeHandled > 0) {
      index += sizeHandled;
    } else {
      break;
    }
  }
  _recvBuffer.removeLeft(index);
}

std::shared_ptr<BvhEuler2Quat> CMCPApplication::bvhEuler2Quat() {
  if (nullptr == _bvhEuler2Quat) {
    _bvhEuler2Quat =
        std::make_shared<BvhEuler2Quat>(*_settings, *_renderSettings);
  }
  return _bvhEuler2Quat;
}

std::shared_ptr<CoordinateSystem> CMCPApplication::coordinateSystem() {
  if (nullptr == _coordinateSystem) {
    _coordinateSystem = std::make_shared<CoordinateSystem>(*_renderSettings);
  }
  return _coordinateSystem;
}

EMCPError CMCPApplication::handleCalcPackage(
    MCPEvent_t *pEvent, uint32_t *unEvent,
    const std::vector<std::shared_ptr<calc::Package>> &calcFrames) {
  EMCPError r = Error_None;
  auto frm = calcFrames.back();

  if (pEvent[0].size == sizeof(MCPEvent_t)) {
    auto iter = _mapAvatar.find(frm->avatarIndex());
    std::shared_ptr<CMCPAvatar> avatar;
    if (iter != _mapAvatar.end()) {
      avatar = iter->second;
    } else {
      avatar = std::make_shared<CMCPAvatar>(_settings);
      avatar->setBvhEuler2Quat(bvhEuler2Quat());
      avatar->setCoordinateSystem(coordinateSystem());
      _mapAvatar.emplace(frm->avatarIndex(), avatar);
    }
    (*avatar)(frm);
    pEvent[0].eventType = MCPEvent_AvatarUpdated;
    ;
    pEvent[0].eventData.motionData.avatarHandle =
        CMCPAvatar::Manager::get()->handle(avatar);
    *unEvent = 1;
  } else {
    r = Error_InvalidParameter;
  }
  return r;
}

EMCPError CMCPApplication::updateSensorModuleData(
    PackageCache &packageCache, EVENT_CONTEXT &event_context) {
  if (nullptr == _sensorModuleEventBuilder) {
    _sensorModuleEventBuilder = std::make_shared<SensorModuleEventBuilder>();
  }
  double dfTime;
  EMCPError err_ = Error_None;
  std::size_t numberOfEntities = 0;
  if (packageCache.peekEventTime(dfTime, &numberOfEntities)) {
    if ((numberOfEntities + event_context._size) < event_context._reserved) {
      packageCache.handle(*_sensorModuleEventBuilder);
      err_ = _sensorModuleEventBuilder->build(dfTime, event_context);
    } else {
      err_ = Error_MoreEvent;
    }
  }
  return err_;
}

EMCPError CMCPApplication::updateAvatarData(uint32_t avatarIndex,
                                            PackageCache &packageCache,
                                            EVENT_CONTEXT &event_context) {
  std::shared_ptr<CMCPAvatar> avatar;
  auto iter = _mapAvatar.find(avatarIndex);
  if (iter != _mapAvatar.end()) {
    avatar = iter->second;
  } else {
    avatar = std::make_shared<CMCPAvatar>(_settings);
    avatar->setBvhEuler2Quat(bvhEuler2Quat());
    avatar->setCoordinateSystem(coordinateSystem());
    _mapAvatar.emplace(avatarIndex, avatar);
  }
  EMCPError er_ = Error_None;

  double dfTime = 0.0f;
  if (packageCache.peekEventTime(dfTime)) {
    if (event_context._size < event_context._reserved) {
      packageCache.handle(*avatar);
      event_context.pEvent[event_context._size].fTimestamp = dfTime;
      event_context.pEvent[event_context._size].eventType =
          MCPEvent_AvatarUpdated;
      event_context.pEvent[event_context._size]
          .eventData.motionData.avatarHandle =
          CMCPAvatar::Manager::get()->handle(avatar);
      ++(event_context._size);
    } else {
      er_ = Error_MoreEvent;
    }
  }
  return er_;
}

EMCPError CMCPApplication::updateTrackerData(uint32_t trackerIndex,
                                             PackageCache &packageCache,
                                             EVENT_CONTEXT &event_context) {
  std::shared_ptr<CMCPTracker> tracker;
  auto iter = _mapTracker.find(trackerIndex);
  if (iter != _mapTracker.end()) {
    tracker = iter->second;
  } else {
    tracker = std::make_shared<CMCPTracker>(_socket);
    tracker->setBvhEuler2Quat(bvhEuler2Quat());
    tracker->setCoordinateSystem(coordinateSystem());
    _mapTracker.emplace(trackerIndex, tracker);
  }
  EMCPError err_ = Error_None;
  double dfTime = 0.0f;
  if (packageCache.peekEventTime(dfTime)) {
    if (event_context._size < event_context._reserved) {
      packageCache.handle(*tracker);
      event_context.pEvent[event_context._size].fTimestamp = dfTime;
      event_context.pEvent[event_context._size].eventType =
          MCPEvent_TrackerUpdated;
      event_context.pEvent[event_context._size]
          .eventData.trackerData._trackerHandle = tracker->handle();
      ++(event_context._size);
    } else {
      err_ = Error_MoreEvent;
    }
  }
  return err_;
}

EMCPError CMCPApplication::updateAliceData(uint32_t aliceIndex,
                                           PackageCache &packageCache,
                                           EVENT_CONTEXT &event_context) {
  EMCPEventType event = MCPEvent_None;
  std::shared_ptr<alice::CMCPBasicData> guy;
  auto iter = _mapAlice.find(aliceIndex);
  if (iter != _mapAlice.end()) {
    guy = iter->second;
    switch (aliceIndex) {
      case alice::ImuPackageIndex:
        event = MCPEvent_AliceIMUUpdated;
        break;
      case alice::MarkerPackageIndex:
        event = MCPEvent_AliceMarkerUpdated;
        break;
      case alice::TrackerPackageIndex:
        event = MCPEvent_AliceTrackerUpdated;
        break;
      case alice::RigidbodyPackageIndex:
        event = MCPEvent_AliceRigidbodyUpdated;
        break;
      default:
        break;
    }
  } else {
    switch (aliceIndex) {
      case alice::ImuPackageIndex:
        guy = std::make_shared<alice::CMCPIMUReceiver>();
        event = MCPEvent_AliceIMUUpdated;
        break;
      case alice::MarkerPackageIndex:
        guy = std::make_shared<alice::CMCPMarkerReceiver>();
        event = MCPEvent_AliceMarkerUpdated;
        break;
      case alice::TrackerPackageIndex:
        guy = std::make_shared<alice::CMCPPWRReceiver>();
        event = MCPEvent_AliceTrackerUpdated;
        break;
      case alice::RigidbodyPackageIndex:
        guy = std::make_shared<alice::CMCPRigidbodyReceiver>();
        event = MCPEvent_AliceRigidbodyUpdated;
        break;
      default:
        throw std::runtime_error("illegal alice data type");
        break;
    }
    _mapAlice.emplace(aliceIndex, guy);
  }

  EMCPError err_ = Error_None;

  double dfTime = 0.0f;
  if (packageCache.peekEventTime(dfTime)) {
    if (event_context._size < event_context._reserved) {
      packageCache.handle(*guy);
      event_context.pEvent[event_context._size].fTimestamp = dfTime;
      event_context.pEvent[event_context._size].eventType = event;
      event_context.pEvent[event_context._size].eventData.pwrData._pwrHandle =
          guy->handle();
      ++(event_context._size);
    } else {
      err_ = Error_MoreEvent;
    }
  }
  return err_;
}

EMCPError CMCPApplication::pollNextErrorEvent(EVENT_CONTEXT &event_context) {
  EMCPError r = Error_None;
  std::unique_ptr<EMCPError> error;
  std::unique_lock<std::mutex> lock(_errorMutex);
  error.swap(_error);
  lock.unlock();
  if (error) {
    if (event_context._size < event_context._reserved) {
      event_context.pEvent[event_context._size].eventType = MCPEvent_Error;
      event_context.pEvent[event_context._size].eventData.systemError.error =
          *error;
      ++(event_context._size);
    } else {
      r = Error_MoreEvent;
    }
  }
  return r;
}

EMCPError CMCPApplication::safeHandleAvatarEventWithoutCache(
    EVENT_CONTEXT &event_context) {
  EMCPError r = Error_None;
  std::shared_lock<std::shared_mutex> lockAvatarEventCache(
      _mutexAvatarEventCache);
  for (auto &cacheItem : _mapPackageCache) {
    if (cacheItem.first == trackerIndex) {
      r = updateTrackerData(cacheItem.first, *cacheItem.second, event_context);
    } else if (cacheItem.first == alice::ImuPackageIndex ||
               cacheItem.first == alice::MarkerPackageIndex ||
               cacheItem.first == alice::TrackerPackageIndex ||
               cacheItem.first == alice::RigidbodyPackageIndex) {
      r = updateAliceData(cacheItem.first, *cacheItem.second, event_context);
    } else if (cacheItem.first != kPNLabAvatarIndex) {
      r = updateAvatarData(cacheItem.first, *cacheItem.second, event_context);
    } else {
      r = updateSensorModuleData(*cacheItem.second, event_context);
    }
    if (r != Error_None) {
      break;
    }
  }
  lockAvatarEventCache.unlock();
  if (r == Error_None) {
    auto iter = std::find_if(_eventPollers.begin(), _eventPollers.end(),
                             [&event_context, &r](auto eventPoller) {
                               r = eventPoller->getEvents(event_context);
                               return r != Error_None;
                             });
    if (iter == _eventPollers.end()) {
      r = pollNextErrorEvent(event_context);
    } else {
      return r;
    }
  }
  return r;
}

EMCPError CMCPApplication::pollNextEventWithCache(
    EVENT_CONTEXT &event_context) {
  if (nullptr != event_context.pEvent && event_context._reserved > 0) {
    EMCPError er_ = pollNextErrorEvent(event_context);
    if (er_ == Error_None) {
      return pollNextAvatarEventEventWithCache(event_context);
    } else {
      return er_;
    }
  } else {
    return Error_InvalidParameter;
  }
}

void CMCPApplication::fillEvent(MCPEvent_t &event,
                                const TO_HANDLE_AVATAR &avatar) {
  // Brian.Wang todo [14/01/2021]
  assert(false);
}

void CMCPApplication::detectAvatarEvent(
    std::list<TO_HANDLE_AVATAR> &avatars,
    std::shared_ptr<PackageCache> avatarCache) {
  double dfTime = 0.0f;
  if (avatarCache->peekEventTime(dfTime)) {
    // Brian.Wang todo [14/01/2021]
    assert(false);
  }
}

bool CMCPApplication::moreEvent() {
  std::shared_lock<std::shared_mutex> lockAvatarEventCache(
      _mutexAvatarEventCache);
  double t = 0.0f;
  for (auto &cache_ : _mapPackageCache) {
    if (cache_.second->peekEventTime(t)) {
      return true;
    }
  }
  return false;
}

EMCPError CMCPApplication::pollNextAvatarEventEventWithCache(
    EVENT_CONTEXT &event_context) {
  std::list<TO_HANDLE_AVATAR> avatars;
  std::shared_lock<std::shared_mutex> lockAvatarEventCache(
      _mutexAvatarEventCache);
  for (auto &cache_ : _mapPackageCache) {
    detectAvatarEvent(avatars, cache_.second);
  }
  lockAvatarEventCache.unlock();
  auto iter = avatars.begin();

  while ((event_context._size < event_context._reserved) &&
         (iter != avatars.end())) {
    event_context.pEvent[event_context._size].eventType =
        MCPEvent_AvatarUpdated;
    fillEvent(event_context.pEvent[event_context._size], *iter);
    ++(event_context._size);
    ++iter;
  }

  if (iter == avatars.end()) {
    return moreEvent() ? Error_MoreEvent : Error_None;
  } else {
    return Error_MoreEvent;
  }
}

std::size_t CMCPApplication::calcEventCount() {
  std::shared_lock<std::shared_mutex> lock(_mutexAvatarEventCache);
  std::size_t size_ = 0;
  std::for_each(_mapPackageCache.begin(), _mapPackageCache.end(),
                [this, &size_](auto &p) {
                  size_ += p.second->countEvents(*_packageEventCounter);
                });

  std::for_each(
      _eventPollers.begin(), _eventPollers.end(),
      [&size_](auto eventPoller) { size_ += eventPoller->countEvents(); });
  assert(nullptr != _messagePort);
  return size_ + 1;
}

EMCPError CMCPApplication::pollNextEventWithoutCache(
    EVENT_CONTEXT &event_context) {
  if (nullptr != event_context.pEvent) {
    if (event_context._reserved >= calcEventCount()) {
      return safeHandleAvatarEventWithoutCache(event_context);
    } else {
      event_context._size = 0;
      return Error_MoreEvent;
    }
  } else if (0 == event_context._reserved) {
    event_context._reserved = static_cast<uint32_t>(calcEventCount());
    return Error_None;
  } else {
    return Error_InvalidParameter;
  }
}

EMCPError CMCPApplication::pollNextEvent(MCPEvent_t *pEvent,
                                         uint32_t *unEvent) {
  std::lock_guard<std::recursive_mutex> pollLock(_pollMutex);
  EVENT_CONTEXT event_context = {pEvent, *unEvent, 0};
  EMCPError error = Error_None;
  if (_cacheEventsIsEnabled) {
    error = pollNextEventWithCache(event_context);
  } else {
    error = pollNextEventWithoutCache(event_context);
  }
  if (*unEvent == 0) {
    *unEvent = event_context._reserved;
  } else {
    *unEvent = event_context._size;
  }
  return error;
}

EMCPError CMCPApplication::getAvatars(MCPAvatarHandle_t *pAvatarHandle,
                                      uint32_t *punAvatarHandle) {
  if (nullptr != pAvatarHandle) {
    if (*punAvatarHandle >= _mapAvatar.size()) {
      std::size_t index = 0;
      for (auto ai : _mapAvatar) {
        pAvatarHandle[index++] = CMCPAvatar::Manager::get()->handle(ai.second);
      }
      *punAvatarHandle = static_cast<uint32_t>(_mapAvatar.size());
      return Error_None;
    } else {
      return Error_InsufficientBuffer;
    }
  } else if (0 == *punAvatarHandle) {
    *punAvatarHandle = static_cast<uint32_t>(_mapAvatar.size());
    return Error_None;
  } else {
    return Error_InvalidParameter;
  }
}

EMCPError CMCPApplication::getSensorModules(
    MCPSensorModuleHandle_t *pSensorModuleHandle,
    uint32_t *punSensorModuleHandle) {
  if (nullptr != _system) {
    return _system->getSensorModules(pSensorModuleHandle,
                                     punSensorModuleHandle);
  } else {
    return EMCPError::Error_NoneMessage;
  }
}

EMCPError CMCPApplication::getTrackers(MCPTrackerHandle_t *pTrackerHandle,
                                       uint32_t *punTrackerHandle) {
  if (nullptr != pTrackerHandle) {
    if (*punTrackerHandle >= _mapTracker.size()) {
      std::size_t index = 0;
      for (auto ai : _mapTracker) {
        pTrackerHandle[index++] = ai.second->handle();
      }
      *punTrackerHandle = static_cast<uint32_t>(_mapTracker.size());
      return Error_None;
    } else {
      return Error_InsufficientBuffer;
    }
  } else if (0 == *punTrackerHandle) {
    *punTrackerHandle = static_cast<uint32_t>(_mapTracker.size());
    return Error_None;
  } else {
    return Error_InvalidParameter;
  }
}

EMCPError CMCPApplication::enableCacheEvents(void) {
#if defined _DEBUG || defined DEBUG
  _cacheEventsIsEnabled = true;
  std::unique_lock<std::shared_mutex> lockAvatarEventCache(
      _mutexAvatarEventCache);
  for (auto &p : _mapPackageCache) {
    p.second = PackageCache::createEventsCache(p.second);
  }
  return Error_None;
#else
  return Error_NotSupported;
#endif
}

EMCPError CMCPApplication::disableCacheEvents(void) {
  _cacheEventsIsEnabled = false;
  std::unique_lock<std::shared_mutex> lockAvatarEventCache(
      _mutexAvatarEventCache);
  for (auto &p : _mapPackageCache) {
    p.second = PackageCache::createEventCache(p.second);
  }
  return Error_None;
}

EMCPError CMCPApplication::cacheEventsIsEnabled(bool *isEnabled) const {
  *isEnabled = _cacheEventsIsEnabled;
  return Error_None;
}

EMCPError CMCPApplication::queuedServerCommand(
    std::shared_ptr<CMCPCommand> command) {
  assert(nullptr != _messagePort);
  _messagePort->queuedCommand(command);
  return Error_None;
}

EMCPError CMCPApplication::registerEventHandler(
    MCPEventHandleProc eventHandleProc, intptr_t userData) {
  if (nullptr == eventHandleProc) {
    return Error_InvalidParameter;
  }
  std::lock_guard<std::mutex> lock(_eventHandlersMutex);
  _eventHandlers.emplace_back(eventHandleProc, userData);
  return Error_None;
}

EMCPError CMCPApplication::unregisterEventHandler(
    MCPEventHandleProc eventHandleProc, intptr_t *userData) {
  if (nullptr == eventHandleProc) {
    return Error_InvalidParameter;
  }
  std::lock_guard<std::mutex> lock(_eventHandlersMutex);
  auto it = std::find_if(_eventHandlers.begin(), _eventHandlers.end(),
      [eventHandleProc](const auto& h) { return h.first == eventHandleProc; });
  if (it == _eventHandlers.end()) {
    return Error_InvalidParameter;
  }
  if (nullptr != userData) {
    *userData = it->second;
  }
  _eventHandlers.erase(it);
  return Error_None;
}

void CMCPApplication::notifyEventHandlers() {
  // Called from network thread: uv_async_send is lock-free and thread-safe.
  // The OS event (eventfd/IOCP) wakes the dispatch loop immediately.
  if (_dispatchDataAsync) {
    _dispatchDataAsync->send();
  }
}

// Fired on the dispatch thread by uv_async_send from the network thread.
void CMCPApplication::DispatchCallable::onData(uv::Async&) {
  app->doDispatch();
}

// Fired on the dispatch thread when close() signals shutdown.
// Closing all handles makes uv_run() return naturally.
void CMCPApplication::DispatchCallable::onClose(uv::Async&) {
  app->closeDispatchHandles();
}

void CMCPApplication::closeDispatchHandles() {
  if (_dispatchDataAsync)  _dispatchDataAsync->close();
  if (_dispatchCloseAsync) _dispatchCloseAsync->close();
}

void CMCPApplication::doDispatch() {
  std::vector<std::pair<MCPEventHandleProc, intptr_t>> handlers;
  {
    std::lock_guard<std::mutex> hlock(_eventHandlersMutex);
    if (_eventHandlers.empty()) {
      return;
    }
    handlers = _eventHandlers;
  }

  std::lock_guard<std::recursive_mutex> pollLock(_pollMutex);
  const uint32_t kMaxEvents = 64;
  MCPEvent_t events[kMaxEvents];

  // Loop to drain all pending events: uv_async_send coalesces multiple sends
  // into a single callback, so one call to doDispatch must consume everything
  // that accumulated while the dispatch thread was busy.
  while (true) {
    events[0].size = sizeof(MCPEvent_t);
    uint32_t count = kMaxEvents;
    pollNextEvent(events, &count);
    if (count == 0) break;
    for (uint32_t i = 0; i < count; ++i) {
      for (auto& handler : handlers) {
        handler.first(&events[i], reinterpret_cast<void*>(handler.second));
      }
    }
  }
}
EMCPError CMCPApplication::getSystem(MCPSystemHandle_t *pSystemHandle) {
  if (nullptr != _system) {
    if (nullptr != pSystemHandle) {
      *pSystemHandle = CMCPSystem::Manager::get()->handle(_system);
      return Error_None;
    } else {
      return Error_InvalidParameter;
    }
  } else {
    return Error_NoneMessage;
  }
}

CMCPApplication::Manager::Manager() : _listApplication() {}

CMCPApplication::Manager::~Manager() {}

CMCPApplication::Manager *CMCPApplication::Manager::get() {
  static Manager sInstance;
  return &sInstance;
}

EMCPError CMCPApplication::Manager::CreateApplication(
    MCPApplicationHandle_t *ulApplicationHandle) {
  auto app = std::make_shared<CMCPApplication>();
  _listApplication.push_back(app);
  *ulApplicationHandle = insert(app);
  return Error_None;
}

EMCPError CMCPApplication::Manager::DestroyApplication(
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [this](auto obj) {
    auto iter =
        std::find(_listApplication.begin(), _listApplication.end(), obj);
    assert(iter != _listApplication.end());
    _listApplication.erase(iter);
    return Error_None;
  });
}

EMCPError CMCPApplication::Manager::SetApplicationSettings(
    MCPSettingsHandle_t ulSettingsHandle,
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [ulSettingsHandle](auto obj) {
    EMCPError error = Error_None;
    auto settings =
        CMCPSettings::Manager::get()->lock(ulSettingsHandle, &error);
    if (error == Error_None) {
      return obj->setSettings(settings);
    } else {
      return error;
    }
  });
}

EMCPError CMCPApplication::Manager::SetApplicationRenderSettings(
    MCPRenderSettingsHandle_t ulRenderSettings,
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [ulRenderSettings](auto obj) {
    std::shared_ptr<CMCPRenderSettings> renderSettings;
    EMCPError error = Error_None;
    renderSettings =
        CMCPRenderSettings::Manager::get()->lock(ulRenderSettings, &error);
    if (nullptr != renderSettings) {
      return obj->setRenderSettings(renderSettings);
    } else {
      return error;
    }
  });
}

EMCPError CMCPApplication::Manager::OpenApplication(
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [](auto obj) { return obj->open(); });
}

EMCPError CMCPApplication::Manager::CloseApplication(
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [](auto obj) { return obj->close(); });
}

EMCPError CMCPApplication::Manager::GetApplicationRigidBodies(
    MCPRigidBodyHandle_t *pRigidBodyHandle, /*[in, out, optional] */
    uint32_t *punRigidBodyHandleSize,       /*[in, out]*/
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [](auto /*obj*/) {
    // Brian.Wang todo [09/12/2020]
    assert(false);
    return Error_NotSupported;
  });
}

EMCPError CMCPApplication::Manager::GetApplicationAvatars(
    MCPAvatarHandle_t *pAvatarHandle, /*[in, out, optional] */
    uint32_t *punAvatarHandle,        /*[in, out]*/
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [&](auto obj) {
    return obj->getAvatars(pAvatarHandle, punAvatarHandle);
  });
}

EMCPError CMCPApplication::Manager::GetApplicationSensorModules(
    MCPSensorModuleHandle_t *pSensorModuleHandle, /*[in, out, optional] */
    uint32_t *punSensorModuleHandle,              /*[in, out]*/
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [&](auto obj) {
    return obj->getSensorModules(pSensorModuleHandle, punSensorModuleHandle);
  });
}

EMCPError CMCPApplication::Manager::GetApplicationTrackers(
    MCPTrackerHandle_t *pTrackerHandle, uint32_t *punTrackerHandle,
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [&](auto obj) {
    return obj->getTrackers(pTrackerHandle, punTrackerHandle);
  });
}

EMCPError CMCPApplication::Manager::PollApplicationNextEvent(
    MCPEvent_t *pEvent /* [in, out,  optional]*/,
    uint32_t *unEvent, /* [in, out] */
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle,
             [&](auto obj) { return obj->pollNextEvent(pEvent, unEvent); });
}

EMCPError CMCPApplication::Manager::EnableApplicationCacheEvents(
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle,
             [&](auto obj) { return obj->enableCacheEvents(); });
}

EMCPError CMCPApplication::Manager::DisableApplicationCacheEvents(
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle,
             [&](auto obj) { return obj->disableCacheEvents(); });
}

EMCPError CMCPApplication::Manager::ApplicationCacheEventsIsEnabled(
    bool *isEnabled, MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle,
             [&](auto obj) { return obj->cacheEventsIsEnabled(isEnabled); });
}

EMCPError CMCPApplication::Manager::QueuedServerCommand(
    MCPCommandHandle_t cmdHandle, /*[in]*/
    MCPApplicationHandle_t ulApplicationHandle) {
  EMCPError error_ = Error_None;
  auto cmd = CMCPCommand::Manager::get()->lock(cmdHandle, &error_);
  if (cmd && (error_ == Error_None)) {
    if (cmd->isComplete()) {
      error_ = run(ulApplicationHandle,
                   [cmd](auto obj) { return obj->queuedServerCommand(cmd); });
    } else {
      error_ = Error_IncompleteCommand;
    }
  }
  return error_;
}
EMCPError CMCPApplication::Manager::RegisterEventHandler(
    MCPEventHandleProc eventHandleProc, intptr_t userData,
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [&](auto obj) {
    return obj->registerEventHandler(eventHandleProc, userData);
  });
}

EMCPError CMCPApplication::Manager::UnregisterEventHandler(
    MCPEventHandleProc eventHandleProc, intptr_t *userData,
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle, [&](auto obj) {
    return obj->unregisterEventHandler(eventHandleProc, userData);
  });
}
EMCPError CMCPApplication::Manager::GetAppplicationSystem(
    MCPSystemHandle_t *pSystemHandle,
    MCPApplicationHandle_t ulApplicationHandle) {
  return run(ulApplicationHandle,
             [&](auto obj) { return obj->getSystem(pSystemHandle); });
}
}  // namespace MocapApi
