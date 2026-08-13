#include <MocapApi.h>
#include <iostream>
#include <vector>
#include <algorithm>

#define STRING(s) #s  
#define VERSION_STRING(major,minor,build,revision) STRING(major.minor.build.revision)  


#define VERIFY(r)                                                    \
  if (auto r_ = (r); r_ != Error_None) {                             \
    std::cout << "\'" << #r "\' return Error : " << r_ << std::endl; \
    throw std::runtime_error("");                                    \
  }

using namespace MocapApi;

class Application {
 public:
  explicit Application(uint16_t port) {
    VERIFY(MCPGetGenericInterface(IMCPApplication_Version,
                           reinterpret_cast<void **>(&_applicationInterface)));
    VERIFY(_applicationInterface->CreateApplication(&_application));

    MCPSettingsHandle_t _settings;
    IMCPSettings *_settingsInterface;
    VERIFY(MCPGetGenericInterface(
        IMCPSettings_Version, reinterpret_cast<void **>(&_settingsInterface)));
    VERIFY(_settingsInterface->CreateSettings(&_settings));
    VERIFY(_settingsInterface->SetSettingsUDP(port, _settings));

    VERIFY(_applicationInterface->SetApplicationSettings(_settings, _application));
    VERIFY(_applicationInterface->OpenApplication(_application));

    VERIFY(_settingsInterface->DestroySettings(_settings));

  }

  ~Application() {
    VERIFY(_applicationInterface->CloseApplication(_application));
    VERIFY(_applicationInterface->DestroyApplication(_application));
  }

  void run(){
    for (;;) {
      std::vector<MCPEvent_t> vEvents;
      uint32_t unEvent = 0;
      VERIFY(_applicationInterface->PollApplicationNextEvent(nullptr, &unEvent,
                                                      _application));
      vEvents.resize(unEvent);
      std::for_each(vEvents.begin(), vEvents.end(),
                    [](MCPEvent_t &ev) { ev.size = sizeof(MCPEvent_t); });
      auto mcpError = _applicationInterface->PollApplicationNextEvent(
          vEvents.data(), &unEvent, _application);
      if (mcpError == Error_None) {
        vEvents.resize(unEvent);
        std::for_each(vEvents.begin(), vEvents.end(),
                      [this](const MCPEvent_t &ev) { handleEvent(ev); });
      } else if (mcpError != Error_MoreEvent) {
        std::cout << "\'mcpApplication->PollApplicationNextEvent(nullptr, "
                     "&unEvent, _application)\' return Error : "
                  << mcpError << std::endl;
        throw std::runtime_error("");
      }
    }
  }


   IMCPApplication * _applicationInterface = nullptr;
   MCPApplicationHandle_t _application = 0;

   private:
   void handleEvent(const MCPEvent_t &ev) {
     switch (ev.eventType) {
       case MCPEvent_AvatarUpdated:
         handleAvatarUpdated(ev.eventData.motionData);
         break;
       case MCPEvent_Error:
         std::cout << "Error occur " << ev.eventData.systemError.error
                   << std::endl;
         break;
       default:
         std::cout << "Unhandled event" << std::endl;
         break;
     }
   }

   void handleAvatarUpdated(const MCPEvent_MotionData_t &motionData) {
     IMCPAvatar *mcpvatar = nullptr;
     VERIFY(MCPGetGenericInterface(IMCPAvatar_Version,
                                   reinterpret_cast<void **>(&mcpvatar)));
     const char *szAvatarName = nullptr;
     VERIFY(mcpvatar->GetAvatarName(&szAvatarName, motionData.avatarHandle));
     std::cout << "Avatar \'" << szAvatarName << "\' updated" << std::endl;

     MCPJointHandle_t rootJointHandle = 0;
     VERIFY(mcpvatar->GetAvatarRootJoint(&rootJointHandle,
                                         motionData.avatarHandle));
     printJointPosture(rootJointHandle);
   }

   void printJointPosture(MCPJointHandle_t jointHandle) const {
     IMCPJoint *mcpJoint = nullptr;
     VERIFY(MCPGetGenericInterface(IMCPJoint_Version,
                                   reinterpret_cast<void **>(&mcpJoint)));
     const char *szJointName = nullptr;
     VERIFY(mcpJoint->GetJointName(&szJointName, jointHandle));
     std::cout << "\t" << szJointName << ":";
     float qx, qy, qz, qw;
     VERIFY(mcpJoint->GetJointLocalRotation(&qx, &qy, &qz, &qw, jointHandle));
     std::cout << "(" << qx << "," << qy << "," << qz << "," << qw << ") ";
     float px, py, pz;
     VERIFY(mcpJoint->GetJointLocalPosition(&px, &py, &pz, jointHandle));
     std::cout << "(" << px << "," << py << "," << pz << ")" << std::endl;
     uint32_t unSizeOfJointHandle = 0;
     VERIFY(
         mcpJoint->GetJointChild(nullptr, &unSizeOfJointHandle, jointHandle));
     if (unSizeOfJointHandle > 0) {
       std::vector<MCPJointHandle_t> vJointHandles;
       vJointHandles.resize(unSizeOfJointHandle);
       VERIFY(mcpJoint->GetJointChild(vJointHandles.data(),
                                      &unSizeOfJointHandle, jointHandle));
       std::for_each(vJointHandles.begin(), vJointHandles.end(),
                     [this](MCPJointHandle_t childJointHandle) {
                       printJointPosture(childJointHandle);
                     });
     }
   }
};

int main(int argc, char ** argv){ 
  std::cout << "Linked by : " 
            << VERSION_STRING(MOCAP_API_VERSION_MAJOR,MOCAP_API_VERSION_MINOR,MOCAP_API_VERSION_BUILD,MOCAP_API_VERSION_REVISION) << ";"
            << " Running at : " << MocapApi::MCPGetMocapApiVersionString()
            << std::endl;
  Application application(std::strtoul(argv[1], nullptr, 10));
  application.run();
  return 0;
}