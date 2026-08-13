#pragma once
#include "MocapApi.h"
#include <list>
#include <memory>
#include "mcp_settings.h"
#include "mcp_render_settings.h"
#include "socket.h"
#include "bvh_application.h"
#include "tracker_application.h"
#include "mcp_avatar.h"
#include "mcp_tracker.h"
#include "bvh_euler_2_quat.h"
#include "coordinate_system.h"
#include "handle_manager.hpp"
#include <shared_mutex>
#include <thread>
#include <condition_variable>
#include "package_cache.h"
#include "alice_package.h"
#include "mcp_alice_data.h"

namespace MocapApi {

class SensorModuleEventBuilder;
class PackageEventCounter;
class CMCPCommand;
struct EVENT_CONTEXT;
class AbstractJsonHandler;
class AbstractEventPoller;
class CMCPSystem;

namespace bidirection {
class MessagePort;
class Message;
}

class CMCPApplication
  : public Socket::Observer {
public:

  CMCPApplication();

  ~CMCPApplication();

  class Manager
    : public IMCPApplication
    , public base::handle_manager<CMCPApplication, MCPApplicationHandle_t> {
  public:

    static Manager * get();

    EMCPError CreateApplication(MCPApplicationHandle_t * ulApplicationHandle);

    EMCPError DestroyApplication(MCPApplicationHandle_t ulApplicationHandle);

    EMCPError SetApplicationSettings(MCPSettingsHandle_t ulSettingsHandle,
      MCPApplicationHandle_t ulApplicationHandle);

    EMCPError SetApplicationRenderSettings(MCPRenderSettingsHandle_t ulRenderSettings,
      MCPApplicationHandle_t ulApplicationHandle);

    EMCPError OpenApplication(MCPApplicationHandle_t ulApplicationHandle);

    EMCPError CloseApplication(MCPApplicationHandle_t ulApplicationHandle);

    EMCPError GetApplicationRigidBodies(
      MCPRigidBodyHandle_t * pRigidBodyHandle,    /*[in, out, optional] */
      uint32_t * punRigidBodyHandleSize,        /*[in, out]*/
      MCPApplicationHandle_t ulApplicationHandle
    );

    EMCPError GetApplicationAvatars(
      MCPAvatarHandle_t * pAvatarHandle,  /*[in, out, optional] */
      uint32_t * punAvatarHandle,         /*[in, out]*/
      MCPApplicationHandle_t ulApplicationHandle
    );

    EMCPError GetApplicationSensorModules(
      MCPSensorModuleHandle_t * pSensorModuleHandle,  /*[in, out, optional] */
      uint32_t * punSensorModuleHandle,         /*[in, out]*/
      MCPApplicationHandle_t ulApplicationHandle
    );

    EMCPError PollApplicationNextEvent(
      MCPEvent_t * pEvent /* [in, out,  optional]*/,
      uint32_t * unEvent, /* [in, out] */
      MCPApplicationHandle_t ulApplicationHandle
    );

    EMCPError EnableApplicationCacheEvents(MCPApplicationHandle_t ulApplicationHandle);

    EMCPError DisableApplicationCacheEvents(MCPApplicationHandle_t ulApplicationHandle);

    EMCPError ApplicationCacheEventsIsEnabled(bool * isEnabled, MCPApplicationHandle_t ulApplicationHandle);

    EMCPError GetApplicationTrackers(
      MCPTrackerHandle_t * pTrackerHandle,  /*[in, out, optional] */
      uint32_t * punTrackerHandle,         /*[in, out]*/
      MCPApplicationHandle_t ulApplicationHandle
    );

    EMCPError QueuedServerCommand(MCPCommandHandle_t cmdHandle,   /*[in]*/
      MCPApplicationHandle_t ulApplicationHandle);

    EMCPError RegisterEventHandler(MCPEventHandleProc eventHandleProc,
      intptr_t userData, MCPApplicationHandle_t ulApplicationHandle) override final;

    EMCPError UnregisterEventHandler(MCPEventHandleProc eventHandleProc,
      intptr_t * userData,
      MCPApplicationHandle_t ulApplicationHandle) override final;

    EMCPError GetAppplicationSystem(MCPSystemHandle_t * pSystemHandle, MCPApplicationHandle_t ulApplicationHandle) override final;

  private:

    std::list<std::shared_ptr<CMCPApplication>> _listApplication;

  private:

    Manager();

    ~Manager();
  };

  EMCPError setSettings(std::shared_ptr<CMCPSettings> settings);

  EMCPError setRenderSettings(std::shared_ptr<CMCPRenderSettings> settings);

  EMCPError open();

  EMCPError close();

  EMCPError pollNextEvent(MCPEvent_t * pEvent,
    uint32_t * unEvent);

  EMCPError getAvatars(MCPAvatarHandle_t * pAvatarHandle,
    uint32_t * punAvatarHandle);

  EMCPError getSensorModules(MCPSensorModuleHandle_t * pSensorModuleHandle,
    uint32_t * punSensorModuleHandle);

  EMCPError getTrackers(MCPTrackerHandle_t * pTrackerHandle,
    uint32_t * punTrackerHandle);

  EMCPError enableCacheEvents(void);

  EMCPError disableCacheEvents(void);

  EMCPError cacheEventsIsEnabled(bool * isEnabled) const;

  EMCPError queuedServerCommand(std::shared_ptr<CMCPCommand> command);

  EMCPError registerEventHandler(MCPEventHandleProc eventHandleProc,
    intptr_t userData);

  EMCPError unregisterEventHandler(MCPEventHandleProc eventHandleProc,
    intptr_t * userData);

  // Called from network thread: signals the dispatch loop via uv_async_send
  void notifyEventHandlers();

  EMCPError getSystem(MCPSystemHandle_t * pSystemHandle);

  CMCPApplication(const CMCPApplication & other) = delete;

  CMCPApplication & operator= (const CMCPApplication & other) = delete;

  CMCPApplication(CMCPApplication && other) = delete;

  CMCPApplication & operator= (CMCPApplication && other) = delete;

  std::shared_ptr<CMCPSystem> _system;

private:

  std::shared_ptr<CMCPSettings> _settings;
  std::shared_ptr<CMCPRenderSettings> _renderSettings;
  std::shared_ptr<Socket> _socket;
  std::shared_ptr<bidirection::MessagePort> _messagePort;
  std::unique_ptr<bvh::PackageParser> _bvhApplication;
  std::unique_ptr<tracker::TrackerPackageParser> _trackerApplication;
  std::unique_ptr<tracker::ConfigPackageParser> _configApplication;
  std::unique_ptr<calc::Parser>   _calcPackageParser;
  std::unique_ptr<alice::Parser>   _alicePackageParser;
  std::unordered_map<uint32_t, std::shared_ptr<CMCPAvatar>> _mapAvatar;
  std::unordered_map<uint32_t, std::shared_ptr<CMCPTracker>> _mapTracker;
  std::unordered_map<uint32_t, std::shared_ptr<alice::CMCPBasicData>> _mapAlice;
  std::shared_ptr<BvhEuler2Quat> _bvhEuler2Quat;
  std::shared_ptr<CoordinateSystem> _coordinateSystem;

  using JsonHandlerMap = std::unordered_map<std::string, std::shared_ptr<AbstractJsonHandler>>;

  JsonHandlerMap _jsonHandlers;

  std::mutex _errorMutex;
  std::unique_ptr<EMCPError> _error;

  bool _cacheEventsIsEnabled;

  std::vector<std::pair<MCPEventHandleProc, intptr_t>> _eventHandlers;
  std::mutex _eventHandlersMutex;

  // Dispatch via libuv Async: lower latency than condition_variable,
  // uses OS-native event (eventfd / IOCP) instead of futex wake.
  struct DispatchCallable : uv::Async::Callable {
    CMCPApplication* app{nullptr};
    void onData(uv::Async&);
    void onClose(uv::Async&);
  };

  DispatchCallable _dispatchCallable;
  std::thread _dispatchThread;
  std::unique_ptr<uv::Loop>  _dispatchLoop;
  std::unique_ptr<uv::Async> _dispatchDataAsync;
  std::unique_ptr<uv::Async> _dispatchCloseAsync;

  void doDispatch();
  void closeDispatchHandles();

  // Protects pollNextEvent from concurrent calls (dispatch thread vs user thread)
  std::recursive_mutex _pollMutex;

  std::shared_mutex _mutexAvatarEventCache;
  std::unordered_map<uint32_t, std::shared_ptr<PackageCache>> _mapPackageCache;

  std::shared_ptr<SensorModuleEventBuilder> _sensorModuleEventBuilder;

  std::unique_ptr<PackageEventCounter> _packageEventCounter;
  std::list<std::shared_ptr<AbstractEventPoller>> _eventPollers;

  EMCPError openSocket();

  void handleBvhData(const Buffer & buf);

  void handleCalcData(const Buffer & buf);

  ssize_t handleBvhDataInternal(const Buffer & buf);

  ssize_t handleCalcDataInternal(const Buffer & buf);

  ssize_t handleCalcMessage(const Buffer & buf);

  ssize_t handleBvhMessage(const Buffer & buf);

  ssize_t handleTrackerMessage(const Buffer & buf);

  ssize_t handleBidirectionMessage(const Buffer & buf);

  template<typename Package>
  void cachePackage(std::shared_ptr<Package> package) {
    std::shared_ptr<PackageCache> cache;
    std::shared_lock<std::shared_mutex> lockAvatarEventCache(_mutexAvatarEventCache);
    auto iter = _mapPackageCache.find(package->avatarIndex());
    if ( iter != _mapPackageCache.end() ) {
      cache = iter->second;
      lockAvatarEventCache.unlock();
    } else {
      lockAvatarEventCache.unlock();
      if ( _cacheEventsIsEnabled ) {
        cache = PackageCache::createEventsCache();
        std::unique_lock<std::shared_mutex> lockAvatarEventCache(_mutexAvatarEventCache);
        _mapPackageCache.emplace(package->avatarIndex(), cache);
      } else {
        cache = PackageCache::createEventCache();
        std::unique_lock<std::shared_mutex> lockAvatarEventCache(_mutexAvatarEventCache);
        _mapPackageCache.emplace(package->avatarIndex(), cache);
      }
    }
    cache->cache(package);
    notifyEventHandlers();
  }

  EMCPError handleCalcPackage(MCPEvent_t * pEvent,
    uint32_t * unEvent,
    const std::vector<std::shared_ptr<calc::Package>> & calcFrames);

  EMCPError pollNextAvatarEventEventWithCache(EVENT_CONTEXT & event_context);

  EMCPError pollNextEventWithoutCache(EVENT_CONTEXT & event_context);

  EMCPError safeHandleAvatarEventWithoutCache(EVENT_CONTEXT & event_context);

  EMCPError pollNextEventWithCache(EVENT_CONTEXT & event_context);

  ssize_t handleBidirectionMessage(const bidirection::Message &);

  struct TO_HANDLE_AVATAR {
    TO_HANDLE_AVATAR(std::shared_ptr<CMCPAvatar> avatar, std::shared_ptr<PackageCache> cache)
      : _avatar(avatar)
      , _cache(cache) { }

    TO_HANDLE_AVATAR(const TO_HANDLE_AVATAR & other)
      : _avatar(other._avatar)
      , _cache(other._cache) { }

    TO_HANDLE_AVATAR & operator= (const TO_HANDLE_AVATAR & other) {
      _avatar = other._avatar;
      _cache = other._cache;
      return *this;
    }

    ~TO_HANDLE_AVATAR() { }

    TO_HANDLE_AVATAR(TO_HANDLE_AVATAR && other) = delete;

    TO_HANDLE_AVATAR & operator= (TO_HANDLE_AVATAR && other) = delete;

    std::shared_ptr<CMCPAvatar> _avatar;
    std::shared_ptr<PackageCache> _cache;
  };

  void detectAvatarEvent(std::list<TO_HANDLE_AVATAR> & avatars,
    std::shared_ptr<PackageCache> avatarCache);

  void fillEvent(MCPEvent_t & event,
    const TO_HANDLE_AVATAR & avatar);

  bool moreEvent();

  std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat();

  std::shared_ptr<CoordinateSystem> coordinateSystem();

  EMCPError updateAvatarData(uint32_t avatarIndex,
    PackageCache & packageCache, EVENT_CONTEXT & event_context);

  EMCPError updateTrackerData(uint32_t trackerIndex,
    PackageCache & packageCache, EVENT_CONTEXT & event_context);

  EMCPError updateAliceData(uint32_t aliceIndex,
    PackageCache & packageCache, EVENT_CONTEXT & event_context);

  EMCPError updateSensorModuleData(
    PackageCache & packageCache, EVENT_CONTEXT & event_context);

  std::size_t calcEventCount();


  EMCPError pollNextErrorEvent(EVENT_CONTEXT & event_context);

  bool _recvConfig;

  libdu::MutableBuffer _configBuf;
  libdu::MutableBuffer _recvBuffer;
};

}