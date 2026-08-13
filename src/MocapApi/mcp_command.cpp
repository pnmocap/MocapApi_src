#include "mcp_command.h"

#include <mutex>

#include "bidirection.h"
#include "command.h"
#include "mcp_calibrate_motion_progress.h"

namespace MocapApi {

struct BaseCommand::Result {
  Result(const nlohmann::json& json_)
      : _message(json_["Message"].get<std::string>()),
        _timeStamp(json_["TimeStamp"].get<double>()),
        _code(json_["Code"].get<uint32_t>()) {}

  const std::string _message;
  const double _timeStamp;
  const uint32_t _code;
};

template <class CommandBase>
class JsonCommand : public CommandBase {
 public:
  template <size_t SizeOfCommand>
  explicit JsonCommand(const char (&command)[SizeOfCommand]) : _json() {
    _json["Type"] = "Command";
    _json["Command"] = command;
    _json["TimeStamp"] = CommandBase::genTimeStamp();
    _json["Index"] = CommandBase::genIndex();
  }

  const nlohmann::json& json() const override final { return _json; }

  bool canHandle(const nlohmann::json& json_) const override final {
    if (_json["Command"] != json_["Command"]) {
      return false;
    }
    if (_json["Index"] != json_["Index"]) {
      return false;
    }
    return true;
  }

  std::shared_ptr<const typename CommandBase::Result> result() override final {
    std::lock_guard<std::mutex> lockResult(_mutexResult);
    return _result;
  }

  EMCPError getProgress(uint32_t progress, intptr_t extra) override {
    // error [2/11/2022 Brian.Wang]
    assert(false);
    return Error_NoneMessage;
  }

  void handleJson(const nlohmann::json& json_, EMCPReplay* pReplay) override {
    if (json_["Type"] == "Result") {
      *pReplay = MCPReplay_Result;
      _result = std::make_shared<typename CommandBase::Result>(json_);
    } else if (json_["Type"] == "Response") {
      *pReplay = MCPReplay_Response;
    } else {
      // error [2/9/2022 Brian.Wang]
      assert(false);
    }
  }

 protected:
  nlohmann::json _json;
  std::mutex _mutexResult;
  std::shared_ptr<typename CommandBase::Result> _result;
};

class StartCaptureCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  StartCaptureCommand() : Super("StartCapture") {}

  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError r = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_DeviceRadio:
        _json["DeviceRadio"] = static_cast<int>(extraLong);
        break;
      case CommandExtraLong_Extra1:
        if (extraLong & StartCaptureFlag_EnablePtp) {
          _json["PTP"] = "ON";
        }
        break;
      default:
        // error [1/10/2022 Brian.Wang]
        assert(false);
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }
};

class StopCaptureCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  StopCaptureCommand() : Super("StopCapture") {
    _json["ExtraFlag"] = "Hibernate";
  }

  EMCPError setExtraFlags(uint32_t extraFlags) override final {
    EMCPError r = Error_None;
    switch (extraFlags) {
      case StopCatpureExtraFlag_SensorsModulesHibernate:
        _json["ExtraFlag"] = "Hibernate";
        break;
      case StopCatpureExtraFlag_SensorsModulesPowerOff:
        _json["ExtraFlag"] = "PowerOff";
        break;
      default:
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }

  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError r = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_DeviceRadio:
        _json["DeviceRadio"] = static_cast<int>(extraLong);
        break;
      case CommandExtraLong_AvatarName:
        _json["AvatarName"] = reinterpret_cast<const char*>(extraLong);
        break;
      default:
        // error [1/10/2022 Brian.Wang]
        assert(false);
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }
};

class ZeroPositionCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  ZeroPositionCommand() : Super("ZeroPosition") {}

  ~ZeroPositionCommand() {}

  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError r = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_DeviceRadio:
        _json["DeviceRadio"] = static_cast<int>(extraLong);
        break;
      case CommandExtraLong_AvatarName:
        _json["AvatarName"] = reinterpret_cast<const char*>(extraLong);
        break;
      default:
        // error [1/10/2022 Brian.Wang]
        assert(false);
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }
};

class PilotSimulationDrivingCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  PilotSimulationDrivingCommand() : Super("PilotSimulationDriving") {}
  ~PilotSimulationDrivingCommand() {}
  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError r = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_DeviceRadio:
        _json["DeviceRadio"] = static_cast<int>(extraLong);
        break;
      case CommandExtraLong_Extra1:
        if (extraLong != 0) {
          _json["Simulation"] = "On";
        } else {
          _json["Simulation"] = "Off";
        }
        break;
      default:
        // error [11/5/2025 Brian.Wang]
        assert(false);
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }
};

class ResumeOriginalPostureCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  ResumeOriginalPostureCommand() : Super("ResumeOriginalPosture") {}

  ~ResumeOriginalPostureCommand() {}

  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError r = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_DeviceRadio:
        _json["DeviceRadio"] = static_cast<int>(extraLong);
        break;
      case CommandExtraLong_AvatarName:
        _json["AvatarName"] = reinterpret_cast<const char*>(extraLong);
        break;
      default:
        // error [1/10/2022 Brian.Wang]
        assert(false);
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }
};
class ResumeOriginalPostureHandsCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  ResumeOriginalPostureHandsCommand() : Super("ResumeOriginalHandsPosture") {}
  ~ResumeOriginalPostureHandsCommand() {}
  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError r = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_DeviceRadio:
        _json["DeviceRadio"] = static_cast<int>(extraLong);
        break;
      case CommandExtraLong_AvatarName:
        _json["AvatarName"] = reinterpret_cast<const char*>(extraLong);
        break;
      default:
        // error [1/10/2022 Brian.Wang]
        assert(false);
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }
};

class ClearZeroMotionDriftCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  ClearZeroMotionDriftCommand() : Super("GPose") {}
  ~ClearZeroMotionDriftCommand() {}

  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError r = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_DeviceRadio:
        _json["DeviceRadio"] = static_cast<int>(extraLong);
        break;
      case CommandExtraLong_AvatarName:
        _json["AvatarName"] = reinterpret_cast<const char*>(extraLong);
        break;
      default:
        // error [1/10/2022 Brian.Wang]
        assert(false);
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }
};

class CalibrateMotionCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  CalibrateMotionCommand()
      : Super("CalibrateMotion"),
        _mutexCalibrateMotionProgress(),
        _calibrateMotionProgress() {}

  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError r = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_DeviceRadio:
        _json["DeviceRadio"] = static_cast<int>(extraLong);
        break;
      case CommandExtraLong_AvatarName:
        _json["AvatarName"] = reinterpret_cast<const char*>(extraLong);
        break;
      case CommandExtraLong_Extra2:
        switch (static_cast<EMCPCalibrateMotionFlag>(extraLong)) {
          case CalibrateMotionFlag_AutoNextStep:
            _json["RunModel"] = "Auto";
            break;
          case CalibrateMotionFlag_ManualNextStep:
            _json["RunModel"] = "Manual";
            break;
          default:
            // Brian.Wang todo [23/10/2023]
            assert(false);
            r = Error_InvalidParameter;
            break;
        }
        break;
      case CommandExtraLong_Extra3:
        switch (static_cast<EMCPCalibrateMotionFlag>(extraLong)) {
          case CalibrateMotionOperation_Next:
            _json["Operation"] = "Next";
            break;
          case CalibrateMotionOperation_Cancel:
            _json["Operation"] = "Cancel";
            break;
          default:
            // Brian.Wang todo [23/10/2023]
            assert(false);
            r = Error_InvalidParameter;
            break;
        }
        break;
      default:
        // error [1/10/2022 Brian.Wang]
        assert(false);
        r = Error_InvalidParameter;
        break;
    }
    return r;
  }

  EMCPError getProgress(uint32_t progress, intptr_t extra) override final {
    if (progress == CommandProgress_CalibrateMotion) {
      std::lock_guard<std::mutex> lockCalibrateMotionProgress(
          _mutexCalibrateMotionProgress);
      if (nullptr != _calibrateMotionProgress) {
        auto* pHandle =
            reinterpret_cast<MCPCalibrateMotionProgressHandle_t*>(extra);
        if (nullptr != pHandle) {
          *pHandle = _calibrateMotionProgress->handle();
          return Error_None;
        } else {
          return Error_InvalidParameter;
        }
      } else {
        return Error_NoneMessage;
      }
    } else {
      return Error_NoneMessage;
    }
  }

  void handleJson(const nlohmann::json& json_,
                  EMCPReplay* pReplay) override final {
    if (json_["Type"] == "Result") {
      *pReplay = MCPReplay_Result;
      _result = std::make_shared<Result>(json_);
    } else if (json_["Type"] == "Response") {
      *pReplay = MCPReplay_Response;
    } else if (json_["Type"] == "Progress") {
      *pReplay = MCPReplay_Running;

      std::lock_guard<std::mutex> lockCalibrateMotionProgress(
          _mutexCalibrateMotionProgress);
      if (_calibrateMotionProgress) {
        _calibrateMotionProgress->update(json_);
      } else {
        _calibrateMotionProgress =
            std::make_shared<CMCPCalibrateMotionProgress>();
        _calibrateMotionProgress->update(json_);
      }
    } else {
      // error [2/9/2022 Brian.Wang]
      assert(false);
    }
  }

  std::mutex _mutexCalibrateMotionProgress;
  std::shared_ptr<CMCPCalibrateMotionProgress> _calibrateMotionProgress;
};

class StartRecoredCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  StartRecoredCommand() : Super("StartRecored") {}

  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError er = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_Extra0:
        _json["TakeName"] = reinterpret_cast<const char*>(extraLong);
        break;
      case CommandExtraLong_Extra1:
        _json["ReocrdFlags"] = std::to_string(static_cast<uint32_t>(extraLong));
        break;
      case CommandExtraLong_Extra2:
        _json["ReocrdOutput"] = reinterpret_cast<const char*>(extraLong);
        break;
      default:
        er = Error_NotSupported;
        // Brian.Wang todo [04/04/2023]
        assert(false);
        break;
    }
    return er;
  }
};

class StopRecoredCommand : public JsonCommand<BaseCommand> {
  using Super = JsonCommand<BaseCommand>;

 public:
  StopRecoredCommand() : Super("StopRecored") {}
  EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
    EMCPError er = Error_None;
    switch (extraLongIndex) {
      case CommandExtraLong_Extra0:
        _json["ReocrdFlags"] = static_cast<uint32_t>(extraLong);
        break;
      case CommandExtraLong_Extra1:
        _json["ReocrdOutput"] = reinterpret_cast<const char*>(extraLong);
        break;
      default:
        er = Error_NotSupported;
        // Brian.Wang todo [04/04/2023]
        assert(false);
        break;
    }
    return er;
  }
};

CMCPCommand::Manager::Manager()
    : IMCPCommand(), base::handle_manager<CMCPCommand, MCPCommandHandle_t>() {}

CMCPCommand::Manager::~Manager() {}

CMCPCommand::Manager* CMCPCommand::Manager::get() {
  static Manager instance;
  return &instance;
}

EMCPError CMCPCommand::Manager::CreateCommand(uint32_t cmd,
                                              MCPCommandHandle_t* handle_) {
  auto command = std::make_shared<CMCPCommand>();
  auto res = command->init(cmd);
  if (res == Error_None) {
    _listCommand.push_back(command);
    *handle_ = insert(command);
  }
  return res;
}

EMCPError CMCPCommand::Manager::SetCommandExtraFlags(
    uint32_t extraFlags, MCPCommandHandle_t handle_) {
  return run(handle_, [this, extraFlags](auto obj) {
    obj->setExtraFlags(extraFlags);
    return Error_None;
  });
}

EMCPError CMCPCommand::Manager::SetCommandExtraLong(
    uint32_t extraLongIndex, intptr_t extraLong, MCPCommandHandle_t handle_) {
  return run(handle_, [this, extraLongIndex, extraLong](auto obj) {
    obj->setExtraLong(extraLongIndex, extraLong);
    return Error_None;
  });
}

EMCPError CMCPCommand::Manager::GetCommandResultMessage(
    const char** pMsg, MCPCommandHandle_t handle_) {
  return run(handle_,
             [this, pMsg](auto obj) { return obj->getResultMessage(pMsg); });
}

EMCPError CMCPCommand::Manager::GetCommandResultCode(
    uint32_t* pResCode, MCPCommandHandle_t handle_) {
  return run(handle_, [this, pResCode](auto obj) {
    return obj->getResultCode(pResCode);
  });
}

EMCPError CMCPCommand::Manager::GetCommandProgress(uint32_t progress,
                                                   intptr_t extra,
                                                   MCPCommandHandle_t handle_) {
  return run(handle_, [this, progress, extra](auto obj) {
    return obj->getProgress(progress, extra);
  });
}

EMCPError CMCPCommand::Manager::DestroyCommand(MCPCommandHandle_t handle_) {
  return run(handle_, [this](auto obj) {
    auto iter = std::find(_listCommand.begin(), _listCommand.end(), obj);
    assert(iter != _listCommand.end());
    _listCommand.erase(iter);
    return Error_None;
  });
}

EMCPError CMCPCommand::Manager::DuplicateCommand(
    MCPCommandHandle_t* duplicateCmd, MCPCommandHandle_t handle_) {
  // Brian.Wang todo [30/03/2023]
  assert(false);
  return Error_NotSupported;
}

EMCPError CMCPCommand::Manager::AddCommandExtraLong(
    uint32_t extraLongIndex, intptr_t extraLong, MCPCommandHandle_t handle_) {
  // Brian.Wang todo [28/03/2023]
  assert(false);
  return Error_NotSupported;
}

EMCPError CMCPCommand::Manager::GetCommandExtraLong(
    uint32_t extraLongIndex, intptr_t* pExtraLong, MCPCommandHandle_t handle_) {
  // Brian.Wang todo [30/03/2023]
  assert(false);
  return Error_NotSupported;
}

EMCPError CMCPCommand::Manager::RemoveCommandExtraLong(
    uint32_t extraLongIndex, MCPCommandHandle_t handle_) {
  // Brian.Wang todo [28/03/2023]
  assert(false);
  return Error_NotSupported;
}

EMCPError CMCPCommand::Manager::GetCommandTag(uint32_t* pTag,
                                              MCPCommandHandle_t handle_) {
  // Brian.Wang todo [30/03/2023]
  assert(false);
  return Error_NotSupported;
}

CMCPCommand::CMCPCommand() : _command() {}

CMCPCommand::~CMCPCommand() {}

EMCPError CMCPCommand::init(uint32_t cmd) {
  EMCPError res = Error_None;
  switch (cmd) {
    case CommandStartCapture:
      _command = std::make_unique<StartCaptureCommand>();
      break;
    case CommandStopCapture:
      _command = std::make_unique<StopCaptureCommand>();
      break;
    case CommandZeroPosition:
      _command = std::make_unique<ZeroPositionCommand>();
      break;
    case CommandCalibrateMotion:
      _command = std::make_unique<CalibrateMotionCommand>();
      break;
    case CommandStartRecored:
      _command = std::make_unique<StartRecoredCommand>();
      break;
    case CommandStopRecored:
      _command = std::make_unique<StopRecoredCommand>();
      break;
    case CommandResumeOriginalPosture:
      _command = std::make_unique<ResumeOriginalPostureCommand>();
      break;
    case CommandResumeOriginalHandsPosture:
      _command = std::make_unique<ResumeOriginalPostureHandsCommand>();
      break;
    case CommandClearZeroMotionDrift:
      _command = std::make_unique<ClearZeroMotionDriftCommand>();
      break;
    case CommandPilotSimulationDriving:
      _command = std::make_unique<PilotSimulationDrivingCommand>();
      break;
    default:
      res = Error_InvalidParameter;
      break;
  }
  return res;
}

void CMCPCommand::setExtraFlags(uint32_t extraFlags) {
  assert(nullptr != _command);

  _command->setExtraFlags(extraFlags);
}

void CMCPCommand::setExtraLong(uint32_t extraLongIndex, intptr_t extraLong) {
  assert(nullptr != _command);

  _command->setExtraLong(extraLongIndex, extraLong);
}

EMCPError CMCPCommand::getResultMessage(const char** pMsg) {
  assert(nullptr != _command);

  auto r = _command->result();
  if (r) {
    *pMsg = r->_message.data();
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPCommand::getResultCode(uint32_t* pResCode) {
  assert(nullptr != _command);

  auto r = _command->result();
  if (r) {
    *pResCode = r->_code;
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPCommand::getProgress(uint32_t progress, intptr_t extra) {
  assert(nullptr != _command);
  return _command->getProgress(progress, extra);
}

BaseCommand& CMCPCommand::internal() {
  assert(nullptr != _command);

  return *_command;
}

bool CMCPCommand::isComplete() const {
  bool complete_ = false;
  if (nullptr != _command) {
    complete_ = _command->isComplete();
  }
  return complete_;
}
}  // namespace MocapApi