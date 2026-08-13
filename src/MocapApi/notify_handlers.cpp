#include "notify_handlers.h"

#include <list>
#include <nlohmann/json.hpp>
#include <unordered_map>

#include "debug.h"
#include "mcp_application.h"
#include "mcp_record_notify.h"
#include "mcp_system.h"

using namespace MocapApi;

NotifyBase::NotifyBase(EMCPNotify type_,
                       std::unique_ptr<MocapApi::JSON_MESSAGE> message)
    : _type(type_), _message(std::move(message)) {}

NotifyBase::~NotifyBase() {}

const MocapApi::JSON_MESSAGE& NotifyBase::message(void) const {
  return *_message;
}
void NotifyBase::update(std::unique_ptr<MocapApi::JSON_MESSAGE> message) {
  _message = std::move(message);
}

class NotifyHandler::Impl {
 public:
  Impl(CMCPApplication* application_) : _application(application_) {}

  void handleMessage(const std::string& name,
                     std::shared_ptr<const nlohmann::json> obj) {
    auto iter = kHandlers.find(name);
    if (iter != kHandlers.end()) {
      (this->*(iter->second))(obj);
    } else {
      debug::log::get()->warn("Don't support this notify type {}!", name);
    }
  }
  void handleMasterInfo(std::shared_ptr<const nlohmann::json> obj) {
    if (nullptr != _application->_system) {
      if (_application->_system->update(obj)) {
        std::lock_guard<std::mutex> lockNotifies(_mutexPendingNotifies);
        _pendingNotifies.push_back(_application->_system);
      }
    } else {
      auto msg = std::make_unique<JSON_MESSAGE>();
      msg->_json = std::move(obj);
      _application->_system = std::make_shared<CMCPSystem>(std::move(msg));
      std::lock_guard<std::mutex> lockNotifies(_mutexPendingNotifies);
      _pendingNotifies.push_back(_application->_system);
    }
  }
  void handleRecordStartedEvent(std::shared_ptr<const nlohmann::json> obj) {
    auto msg = std::make_unique<JSON_MESSAGE>();
    msg->_json = std::make_shared<const nlohmann::json>(
        std::move((*obj)["RecordStarted"]));
    std::lock_guard<std::mutex> lockNotifies(_mutexPendingNotifies);
    _pendingNotifies.push_back(std::make_shared<CMCPRecordNotify>(
        Notify_RecordStarted, std::move(msg)));
  }
  void handleRecordStopedEvent(std::shared_ptr<const nlohmann::json> obj) {
    auto msg = std::make_unique<JSON_MESSAGE>();
    msg->_json = std::make_shared<const nlohmann::json>(
        std::move((*obj)["RecordStoped"]));
    std::lock_guard<std::mutex> lockNotifies(_mutexPendingNotifies);
    _pendingNotifies.push_back(std::make_shared<CMCPRecordNotify>(
        Notify_RecordStoped, std::move(msg)));
  }
  void handleRecordFinishedEvent(std::shared_ptr<const nlohmann::json> obj) {
    auto msg = std::make_unique<JSON_MESSAGE>();
    msg->_json = std::make_shared<const nlohmann::json>(
        std::move((*obj)["RecordFinished"]));
    std::lock_guard<std::mutex> lockNotifies(_mutexPendingNotifies);
    _pendingNotifies.push_back(std::make_shared<CMCPRecordNotify>(
        Notify_RecordFinished, std::move(msg)));
  }
  void handleImmusInfo(std::shared_ptr<const nlohmann::json> obj) {
    if (nullptr == _application->_system) {
      return;
    }
    if (_application->_system->update(obj)) {
      std::lock_guard<std::mutex> lockNotifies(_mutexPendingNotifies);
      _pendingNotifies.push_back(_application->_system);
    }
  }
  void handleType(std::shared_ptr<const nlohmann::json> /*obj*/) {}
  void handleTimeStamp(std::shared_ptr<const nlohmann::json> /*obj*/) {}
  void handleIndex(std::shared_ptr<const nlohmann::json> /*obj*/) {}

  uint32_t countEvents(void) {
    std::unique_lock<std::mutex> lock(_mutexPendingNotifies);
    if (_pendingNotifies.empty()) {
      return 0;
    } else {
      if (_readyNotifies.empty()) {
        _readyNotifies.swap(_pendingNotifies);
      } else {
        std::copy(_pendingNotifies.begin(), _pendingNotifies.end(),
                  std::back_inserter(_readyNotifies));
        _pendingNotifies.clear();
      }
      lock.unlock();
      return _readyNotifies.size();
    }
  }

  EMCPError getEvents(EVENT_CONTEXT& event_context) {
    _dyingNotifies.clear();

    while (event_context._reserved > event_context._size &&
           !_readyNotifies.empty()) {
      auto n = _readyNotifies.front();
      _dyingNotifies.push_back(n);
      _readyNotifies.pop_front();

      auto& ev = event_context.pEvent[event_context._size];
      ev.fTimestamp = std::clock() / double(CLOCKS_PER_SEC);
      ev.eventType = MCPEvent_Notify;
      ev.eventData.notifyData._notify = n->type();
      ev.eventData.notifyData._notifyHandle = GetNotifyHandle(n);
      ++event_context._size;
    }
    return _readyNotifies.empty() ? Error_None : Error_MoreEvent;
  }

  uint64_t GetNotifyHandle(std::shared_ptr<NotifyBase> notify_) {
    auto iter = kGetNotifyHandleMap.find(notify_->type());
    if (iter != kGetNotifyHandleMap.end()) {
      return (this->*(iter->second))(notify_);
    } else {
      // Brian.Wang todo [03/04/2023]
      assert(false);
      return 0;
    }
  }

  using MessageHandlerProc =
      void (Impl::*)(std::shared_ptr<const nlohmann::json> obj);
  using HandlerMap = std::unordered_map<std::string, MessageHandlerProc>;
  using GetNotifyHandleProc =
      uint64_t (Impl::*)(std::shared_ptr<NotifyBase> notify_);
  using GetNotifyHandleMap =
      std::unordered_map<EMCPNotify, GetNotifyHandleProc>;

  static const HandlerMap kHandlers;
  static const GetNotifyHandleMap kGetNotifyHandleMap;

  std::mutex _mutexPendingNotifies;
  std::list<std::shared_ptr<NotifyBase>> _pendingNotifies;

  std::list<std::shared_ptr<NotifyBase>> _readyNotifies;

  std::list<std::shared_ptr<NotifyBase>> _dyingNotifies;
  CMCPApplication* _application;

  uint64_t GetRecordNotifyHandle(std::shared_ptr<NotifyBase> notify_) {
    return CMCPRecordNotify::Manager::get()->insert(
        std::static_pointer_cast<CMCPRecordNotify>(notify_));
  }
  uint64_t GetSystemNotifyHandle(std::shared_ptr<NotifyBase> notify_) {
    return CMCPSystem::Manager::get()->insert(
        std::static_pointer_cast<CMCPSystem>(notify_));
  }
};

const NotifyHandler::Impl::HandlerMap NotifyHandler::Impl::kHandlers = {
    {"RecordStarted", &Impl::handleRecordStartedEvent},
    {"RecordStoped", &Impl::handleRecordStopedEvent},
    {"RecordFinished", &Impl::handleRecordFinishedEvent},
    {"MasterInfo", &Impl::handleMasterInfo},
    {"Immus", &Impl::handleImmusInfo},
    {"Type", &Impl::handleType},
    {"TimeStamp", &Impl::handleTimeStamp},
    {"Index", &Impl::handleIndex},
    /*
    * e Index!
The thread 63384 has exited with code 0 (0x0).
[2025-01-10 15:17:42.577] [MocapApi] [warning] Don't support this notify type
TimeStamp! [2025-01-10 15:17:47.483] [MocapApi] [warning] Don't support this
notify type Type! [2025-01-10 15:17:47.484] [MocapApi] [warning] Don't support
this notify type ! [2025-01-10 15:17:47.484] [MocapApi] [warning] Don't
support this notify type Index!
    */
    {}};

const NotifyHandler::Impl::GetNotifyHandleMap
    NotifyHandler::Impl::kGetNotifyHandleMap = {
        {Notify_RecordStarted, &Impl::GetRecordNotifyHandle},
        {Notify_RecordStoped, &Impl::GetRecordNotifyHandle},
        {Notify_RecordFinished, &Impl::GetRecordNotifyHandle},
        {Notify_SystemUpdated, &Impl::GetSystemNotifyHandle}};

NotifyHandler::NotifyHandler(CMCPApplication* application_)
    : _impl(std::make_unique<Impl>(application_)) {}

NotifyHandler::~NotifyHandler() {}

NotifyHandler::Impl* NotifyHandler::impl() const { return _impl.get(); }

void NotifyHandler::operator()(MocapApi::JSON_MESSAGE& msg) {
  assert(nullptr != _impl);

  for (auto iter = msg._json->begin(); iter != msg._json->end(); ++iter) {
    _impl->handleMessage(iter.key(), msg._json);
  }
}

uint32_t NotifyHandler::countEvents(void) const {
  assert(nullptr != _impl);

  return _impl->countEvents();
}

EMCPError NotifyHandler::getEvents(EVENT_CONTEXT& event_context) {
  assert(nullptr != _impl);

  return _impl->getEvents(event_context);
}