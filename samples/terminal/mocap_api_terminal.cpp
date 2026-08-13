#include <MocapApi.h>

#include <algorithm>
#include <atomic>
#include <cassert>
#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "conio"

#define VERIFY(expr)                                                         \
  if (auto er_ = expr; er_ != MocapApi::Error_None) {                        \
    std::cerr << "Error: " << #expr << "return " << er_ << ". (" << __LINE__ \
              << ":" << __FILE__ << ")" << std::endl;                        \
    throw std::runtime_error("");                                            \
  }

std::map<std::string, std::string> parseArgs(int argc, char** argv) {
  std::map<std::string, std::string> args;
  for (int i = 1; i < argc; ++i) {
    if (argv[i][0] == '-') {
      args[argv[i] + 1] = argv[i + 1];
      ++i;
    }
  }
  return std::move(args);
}
struct MocoapApiTerminal {
  MocoapApiTerminal(int argc, char** argv)
      : _args(parseArgs(argc, argv)),_thread(
            std::bind(&MocoapApiTerminal::run, this)) {}

  ~MocoapApiTerminal() {
    if (_thread.joinable()) {
      _thread.join();
    }
  }

  void quit() { _running = false; }
  void restart() { 
    _running = false;
    if (_thread.joinable()) {
      _thread.join();
    }
    _running = true;
    _needStartCapture = true;
    _thread.swap(std::thread(std::bind(&MocoapApiTerminal::run, this)));
  }

 private:
  const std::map<std::string, std::string> _args;
  std::thread _thread;

  std::mutex _taskListMutext;
  std::list<std::function<void(void)>> _taskList;
  std::atomic<bool> _running = true;
  MocapApi::MCPApplicationHandle_t _applicationHandle = 0;
  MocapApi::MCPCommandHandle_t _pendingCommandHandle = 0;
  std::string _pendingCommandTitle;
  bool _needStartCapture = true;

  void run() {
    MocapApi::IMCPApplication* imcpApplication = nullptr;
    VERIFY(MocapApi::MCPGetGenericInterface(
        MocapApi::IMCPApplication_Version,
        reinterpret_cast<void**>(&imcpApplication)));
    VERIFY(imcpApplication->CreateApplication(&_applicationHandle));
    setApplication();
    VERIFY(imcpApplication->OpenApplication(_applicationHandle));
    while (_running) {
      for (;;) {
        uint32_t sizeOfEvents = 0;
        VERIFY(imcpApplication->PollApplicationNextEvent(nullptr, &sizeOfEvents,
                                                         _applicationHandle));
        if (sizeOfEvents > 0) {
          std::vector<MocapApi::MCPEvent_t> events(sizeOfEvents);
          std::for_each(events.begin(), events.end(), [](auto& ev) {
            ev.size = sizeof(MocapApi::MCPEvent_t);
          });
          auto err_ = (imcpApplication->PollApplicationNextEvent(
              events.data(), &sizeOfEvents, _applicationHandle));
          if (err_ == MocapApi::Error_None) {
            events.resize(sizeOfEvents);
            std::for_each(events.begin(), events.end(),
                          [this](auto& ev) { handleEvents(ev); });
            break;
          } else if (err_ != MocapApi::Error_MoreEvent) {
            std::cerr << "Error: PollApplicationNextEvent failed. (" << err_
                      << ")" << std::endl;
            throw std::runtime_error("");
          }
        }
      }

      runTasks();
    }
    VERIFY(imcpApplication->CloseApplication(_applicationHandle));
    runTasks();
    VERIFY(imcpApplication->DestroyApplication(_applicationHandle));
  }

  void runTasks() {
    decltype(_taskList) taskList;
    std::unique_lock<std::mutex> lock(_taskListMutext);
    taskList.swap(_taskList);
    lock.unlock();
    std::for_each(taskList.begin(), taskList.end(),
                  [](const auto& task) { task(); });
  }
  void setApplication() {
    MocapApi::IMCPSettings* imcpSettings = nullptr;
    VERIFY(MocapApi::MCPGetGenericInterface(MocapApi::IMCPSettings_Version,
                                            (void**)&imcpSettings));
    MocapApi::MCPSettingsHandle_t settingsHandle = 0;
    VERIFY(imcpSettings->CreateSettings(&settingsHandle));
    // -sa=127.0.0.1 -sp=8080 -ca=127.0.0.1 -cp=8002 [2/5/2025 Brian.Wang]
    std::string serverIp = _args.find("sa")->second;
    auto serverPort = std::strtoul(_args.find("sp")->second.data(), nullptr, 10);
    VERIFY(imcpSettings->SetSettingsUDPServer(
        serverIp.data(), static_cast<uint16_t>(serverPort), settingsHandle));
    auto clientPort = std::strtoul(_args.find("cp")->second.data(), nullptr, 10);
    if (auto iter = _args.find("ca"); iter != _args.end()) {
      std::string clientIp = iter->second;
      VERIFY(imcpSettings->SetSettingsUDPEx(
          clientIp.data(), static_cast<uint16_t>(clientPort), settingsHandle));
    } else {
      std::string clientIp = iter->second;
      VERIFY(imcpSettings->SetSettingsUDP(static_cast<uint16_t>(clientPort),
                                          settingsHandle));
    }

    MocapApi::IMCPApplication* imcpApplication = nullptr;
    VERIFY(MocapApi::MCPGetGenericInterface(
        MocapApi::IMCPApplication_Version,
        reinterpret_cast<void**>(&imcpApplication)));
    VERIFY(imcpApplication->SetApplicationSettings(settingsHandle,
                                                   _applicationHandle));
    VERIFY(imcpSettings->DestroySettings(settingsHandle));
  }
  void handleEvents(const MocapApi::MCPEvent_t& ev) {
    switch (ev.eventType) {
      case MocapApi::MCPEvent_AvatarUpdated:
        handleAvatarUpdated(ev.eventData.motionData);
        break;
      case MocapApi::MCPEvent_CommandReply:
        handleCommandRespond(ev.eventData.commandRespond);
        break;
      case MocapApi::MCPEvent_Notify:
        handleNotify(ev.eventData.notifyData);
        break;
      default:
        // Brian.Wang todo [05/02/2025]
        assert(false);
        break;
    }
  }
  void handleNotify(const MocapApi::MCPEvent_NotifyData_t& notifyData) {
    if (notifyData._notify != MocapApi::Notify_SystemUpdated) {
      std::cerr << "Error: Notify code (" << notifyData._notify
                << ")is not supported." << std::endl;
      return;
    }
    if (_needStartCapture) {
      MocapApi::IMCPCommand* imcpCommand = nullptr;
      VERIFY(MocapApi::MCPGetGenericInterface(
          MocapApi::IMCPCommand_Version,
          reinterpret_cast<void**>(&imcpCommand)));
      MocapApi::MCPCommandHandle_t commandHandle = 0;
      VERIFY(imcpCommand->CreateCommand(MocapApi::CommandStartCapture,
                                        &commandHandle));
      queueCommand(commandHandle, "StartCapture");
      _needStartCapture = false;
    }

#if 0  // tdo [05/02/2025 Brian.Wang]
    MocapApi::IMCPApplication* imcpApplication = nullptr;
    VERIFY(MocapApi::MCPGetGenericInterface(
        MocapApi::IMCPApplication_Version,
        reinterpret_cast<void**>(&imcpApplication)));
    MocapApi::MCPSystemHandle_t systemHandle = 0;
    VERIFY(imcpApplication->GetAppplicationSystem(&systemHandle,
                                                  _applicationHandle));
    assert(systemHandle == notifyData._notifyHandle);
#endif
    MocapApi::MCPSystemHandle_t systemHandle = notifyData._notifyHandle;
    MocapApi::IMCPSystem* imcpSystem = nullptr;
    VERIFY(MocapApi::MCPGetGenericInterface(
        MocapApi::IMCPSystem_Version, reinterpret_cast<void**>(&imcpSystem)));
    const char* masterSerialNumber = nullptr;
    VERIFY(
        imcpSystem->GetMasterSerialNumber(&masterSerialNumber, systemHandle));
    std::cout << "Master Serial Number: " << masterSerialNumber << std::endl;
    const char* masterFirmwareVersion = nullptr;
    VERIFY(imcpSystem->GetMasterVersion(&masterFirmwareVersion, systemHandle));
    std::cout << "Master Firmware Version: " << masterFirmwareVersion
              << std::endl;
    uint32_t sizeOfSensorModules = 0;
    auto err = imcpSystem->GetSensorModules(nullptr, &sizeOfSensorModules,
                                            systemHandle);
    if (MocapApi::Error_NoneMessage == err) {
      return;
    }
    VERIFY(err);
  }
  void handleAvatarUpdated(const MocapApi::MCPEvent_MotionData_t& motionData) {
    std::cout << "Avatar updated." << std::endl;
    if (_needStartCapture) {
      _needStartCapture = false;
    }
  }
  void handleCommandRespond(
      const MocapApi::MCPEvent_CommandRespond_t& commandRespond) {
    assert(commandRespond._commandHandle == _pendingCommandHandle);
    MocapApi::IMCPCommand* imcpCommand = nullptr;
    VERIFY(MocapApi::MCPGetGenericInterface(
        MocapApi::IMCPCommand_Version, reinterpret_cast<void**>(&imcpCommand)));
    switch (commandRespond._replay) {
      case MocapApi::MCPReplay_Response:
        break;
      case MocapApi::MCPReplay_Running:
        break;
      case MocapApi::MCPReplay_Result:
        imcpCommand->DestroyCommand(_pendingCommandHandle);
        _pendingCommandHandle = 0;
        std::cout << "Command \"" << _pendingCommandTitle << "\" is done."
                  << std::endl;
        break;
      default:
        break;
    }
  }
  void queueCommand(MocapApi::MCPCommandHandle_t commandHandle,
                    const char* commandTitle) {
    MocapApi::IMCPApplication* imcpApplication = nullptr;
    VERIFY(MocapApi::MCPGetGenericInterface(
        MocapApi::IMCPApplication_Version,
        reinterpret_cast<void**>(&imcpApplication)));
    VERIFY(imcpApplication->QueuedServerCommand(commandHandle,
                                                _applicationHandle));
    _pendingCommandTitle = commandTitle;
    _pendingCommandHandle = commandHandle;
  }
};

#define STRING(s) #s
#define VERSION_STRING(major, minor, build, revision) \
  STRING(major.minor.build.revision)

int main(int argc, char** argv) {
  // Command line arguments:
  // -sa Server IP address
  // -sp Server port number
  // -ca Client IP address
  // -cp Client port number

  std::cout << "MocapApi Interface Version : "
            << VERSION_STRING(MOCAP_API_VERSION_MAJOR, MOCAP_API_VERSION_MINOR,
                              MOCAP_API_VERSION_BUILD,
                              MOCAP_API_VERSION_REVISION)
            << std::endl;
  std::cout << "MocapApi Library Version : "
            << MocapApi::MCPGetMocapApiVersionString() << std::endl;
  MocoapApiTerminal mocoapApiTerminal(argc, argv);
  bool running = true;
  for (;running;){
    switch (conio::getch()) {
      case 's':
        mocoapApiTerminal.restart();
        break;
      case 'q':
        mocoapApiTerminal.quit();
        running = false;
        break;
    }
  }
  return 0;
}