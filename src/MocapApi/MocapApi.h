#ifndef _NOITOM_MOCAPAPI_H
#define _NOITOM_MOCAPAPI_H

#include <cstdint>

#include "version"

#if defined(_WIN32)
#define MCP_CALLTYPE __cdecl
#ifdef MCP_API_EXPORT
#define MCP_INTERFACE extern "C" __declspec(dllexport)
#elif (defined MCP_API_STATIC)
#define MCP_INTERFACE extern "C"
#else
#define MCP_INTERFACE extern "C" __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(COMPILER_GCC) || defined(__APPLE__)
#define MCP_CALLTYPE
#ifdef MCP_API_EXPORT
#define MCP_INTERFACE extern "C" __attribute__((visibility("default")))
#else
#define MCP_INTERFACE extern "C"
#endif
#else
#error "Unsupported Platform."
#endif

namespace MocapApi {
enum EMCPError {
  Error_None = 0,
  Error_MoreEvent,
  Error_InsufficientBuffer,
  Error_InvalidObject,
  Error_InvalidHandle,
  Error_InvalidParameter,
  Error_NotSupported,
  Error_IgnoreUDPSetting,
  Error_IgnoreTCPSetting,
  Error_IgnoreBvhSetting,
  Error_JointNotFound,
  Error_WithoutTransformation,
  Error_NoneMessage,
  Error_NoneParent,
  Error_NoneChild,
  Error_AddressInUse,
  Error_ServerNotReady,
  Error_ClientNotReady,
  Error_IncompleteCommand,
  Error_UDP,
  Error_TCP,
  Error_QueuedCommandFaild,
  Error_InterfaceIncompatible,
};

enum EMCPJointTag {
  JointTag_Invalid = -1,
  JointTag_Hips = 0,
  JointTag_RightUpLeg,
  JointTag_RightLeg,
  JointTag_RightFoot,
  JointTag_LeftUpLeg,
  JointTag_LeftLeg,
  JointTag_LeftFoot,
  JointTag_Spine,
  JointTag_Spine1,
  JointTag_Spine2,
  JointTag_Neck,
  JointTag_Neck1,
  JointTag_Head,
  JointTag_RightShoulder,
  JointTag_RightArm,
  JointTag_RightForeArm,
  JointTag_RightHand,
  JointTag_RightHandThumb1,
  JointTag_RightHandThumb2,
  JointTag_RightHandThumb3,
  JointTag_RightInHandIndex,
  JointTag_RightHandIndex1,
  JointTag_RightHandIndex2,
  JointTag_RightHandIndex3,
  JointTag_RightInHandMiddle,
  JointTag_RightHandMiddle1,
  JointTag_RightHandMiddle2,
  JointTag_RightHandMiddle3,
  JointTag_RightInHandRing,
  JointTag_RightHandRing1,
  JointTag_RightHandRing2,
  JointTag_RightHandRing3,
  JointTag_RightInHandPinky,
  JointTag_RightHandPinky1,
  JointTag_RightHandPinky2,
  JointTag_RightHandPinky3,
  JointTag_LeftShoulder,
  JointTag_LeftArm,
  JointTag_LeftForeArm,
  JointTag_LeftHand,
  JointTag_LeftHandThumb1,
  JointTag_LeftHandThumb2,
  JointTag_LeftHandThumb3,
  JointTag_LeftInHandIndex,
  JointTag_LeftHandIndex1,
  JointTag_LeftHandIndex2,
  JointTag_LeftHandIndex3,
  JointTag_LeftInHandMiddle,
  JointTag_LeftHandMiddle1,
  JointTag_LeftHandMiddle2,
  JointTag_LeftHandMiddle3,
  JointTag_LeftInHandRing,
  JointTag_LeftHandRing1,
  JointTag_LeftHandRing2,
  JointTag_LeftHandRing3,
  JointTag_LeftInHandPinky,
  JointTag_LeftHandPinky1,
  JointTag_LeftHandPinky2,
  JointTag_LeftHandPinky3,
  JointTag_Spine3,
  JointTag_JointsCount
};

typedef uint64_t MCPRigidBodyHandle_t;
class IMCPRigidBody {
 public:
  virtual EMCPError GetRigidBodyRotation(
      float* x, float* y, float* z, float* w,
      MCPRigidBodyHandle_t ulRigidBodyHandle) = 0;

  virtual EMCPError GetRigidBodyPosition(
      float* x, float* y, float* z, MCPRigidBodyHandle_t ulRigidBodyHandle) = 0;

  virtual EMCPError GetRigidBodyStatus(
      int* status, MCPRigidBodyHandle_t ulRigidBodyHandle) = 0;

  virtual EMCPError GetRigidBodyId(int* id,
                                   MCPRigidBodyHandle_t ulRigidBodyHandle) = 0;

  virtual EMCPError GetRigidBodyJointTag(
      EMCPJointTag* jointTag_, MCPRigidBodyHandle_t ulRigidBodyHandle) = 0;

  virtual EMCPError GetRigidBodyAxisAngle(
      float* x, float* y, float* z, float* angle,
      MCPRigidBodyHandle_t ulRigidBodyHandle) = 0;

  virtual EMCPError GetRigidBodyType(
      uint32_t* type,
      MCPRigidBodyHandle_t ulRigidBodyHandle) = 0;

  virtual EMCPError GetRigidBodyName(
      const char** name,
      MCPRigidBodyHandle_t ulRigidBodyHandle) = 0;
};
#define IMCPRigidBody_Version 0, 2

typedef uint64_t MCPTrackerHandle_t;
class IMCPTracker {
 public:
  virtual EMCPError SendMessageData(const char* message, int len,
                                    MCPTrackerHandle_t ulTrackerHandle) = 0;

  virtual EMCPError GetTrackerRotation(float* x, float* y, float* z, float* w,
                                       const char* deviceName,
                                       MCPTrackerHandle_t ulTrackerHandle) = 0;

  virtual EMCPError GetTrackerPosition(float* x, float* y, float* z,
                                       const char* deviceName,
                                       MCPTrackerHandle_t ulTrackerHandle) = 0;

  virtual EMCPError GetTrackerEulerAng(float* x, float* y, float* z,
                                       const char* deviceName,
                                       MCPTrackerHandle_t ulTrackerHandle) = 0;

  virtual EMCPError GetDeviceCount(int* devCount,
                                   MCPTrackerHandle_t ulTrackerHandle) = 0;

  virtual EMCPError GetDeviceName(int serialNum, const char** name,
                                  MCPTrackerHandle_t ulTrackerHandle) = 0;
};
#define IMCPTracker_Version 0, 1

enum EMCPMagEnv {
  kMagEnv_Unknown = -1,
  kMagEnv_Worst = 0,
  kMagEnv_Worse = 1,
  kMagEnv_Bad = 2,
  kMagEnv_Good = 3
};

typedef uint64_t MCPSensorModuleHandle_t;
class IMCPSensorModule {
 public:
  virtual EMCPError GetSensorModulePosture(
      float* x, float* y, float* z, float* w,
      MCPSensorModuleHandle_t sensorModuleHandle) = 0;

  virtual EMCPError GetSensorModuleAngularVelocity(
      float* x, float* y, float* z,
      MCPSensorModuleHandle_t sensorModuleHandle) = 0;

  virtual EMCPError GetSensorModuleAcceleratedVelocity(
      float* x, float* y, float* z,
      MCPSensorModuleHandle_t sensorModuleHandle) = 0;

  virtual EMCPError GetSensorModuleId(
      uint32_t* id, MCPSensorModuleHandle_t sensorModuleHandle) = 0;

  virtual EMCPError GetSensorModuleCompassValue(
      float* x, float* y, float* z,
      MCPSensorModuleHandle_t sensorModuleHandle) = 0;

  virtual EMCPError GetSensorModuleTemperature(
      float* temperature, MCPSensorModuleHandle_t sensorModuleHandle) = 0;

  virtual EMCPError GetSensorModulePostureTimeCode(
      uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* frame,
      uint32_t* rate, MCPSensorModuleHandle_t sensorModuleHandle) = 0;

  virtual EMCPError GetSensorModulePostureTime(
      uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* millisecond,
      MCPSensorModuleHandle_t sensorModuleHandle) = 0;
  virtual EMCPError GetSensorModuleBoundBone(
      EMCPJointTag* bone, MCPSensorModuleHandle_t sensorModuleHandle) = 0;
  virtual EMCPError GetSensorModuleMagEnvValue(
      EMCPMagEnv* pMagEnvValue, MCPSensorModuleHandle_t sensorModuleHandle) = 0;
  virtual EMCPError GetSesnorModulePacketRate(
      float* pRate, MCPSensorModuleHandle_t sensorModuleHandle) = 0;
  virtual EMCPError GetSensorModuleSerialNumber(
      const char** serialNumber,
      MCPSensorModuleHandle_t sensorModuleHandle) = 0;
  virtual EMCPError GetSensorModuleFirmwareVersionString(
      const char** firmwareVersion,
      MCPSensorModuleHandle_t sensorModuleHandle) = 0;
  virtual EMCPError GetSensorModuleFirmwareVersion(
      uint32_t* major, uint32_t* minor, uint32_t* revision, uint32_t* build,
      MCPSensorModuleHandle_t sensorModuleHandle) = 0;
};
#define IMCPSensorModule_Version 0, 2

typedef uint64_t MCPBodyPartHandle_t;
class IMCPBodyPart {
 public:
  virtual EMCPError GetJointPosition(float* x, float* y, float* z,
                                     MCPBodyPartHandle_t bodyPartHandle) = 0;

  virtual EMCPError GetJointDisplacementSpeed(
      float* x, float* y, float* z, MCPBodyPartHandle_t bodyPartHandle) = 0;

  virtual EMCPError GetBodyPartPosture(float* x, float* y, float* z, float* w,
                                       MCPBodyPartHandle_t bodyPartHandle) = 0;
};
#define IMCPBodyPart_Version 0, 1

enum EMCPGroundingState {
  GroundingState_Grounding,
  GroundingState_Flying,
};

typedef uint64_t MCPJointHandle_t;
class IMCPJoint {
 public:
  virtual EMCPError GetJointName(const char** ppStr,
                                 MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointLocalRotation(float* x, float* y, float* z,
                                          float* w,
                                          MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointLocalRotationByEuler(
      float* x, float* y, float* z, MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointLocalPosition(float* x, float* y, float* z,
                                          MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointDefaultLocalPosition(
      float* x, float* y, float* z, MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointChild(MCPJointHandle_t* pJointHandle,
                                  uint32_t* punSizeOfJointHandle,
                                  MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointBodyPart(MCPBodyPartHandle_t* pBodyPartHandle,
                                     MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointSensorModule(
      MCPSensorModuleHandle_t* pSensorModuleHandle,
      MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointTag(EMCPJointTag* pJointTag,
                                MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointNameByTag(const char** ppStr,
                                      EMCPJointTag jointTag) = 0;

  virtual EMCPError GetJointChildJointTag(EMCPJointTag* pJointTag,
                                          uint32_t* punSizeOfJointTag,
                                          EMCPJointTag jointTag) = 0;

  virtual EMCPError GetJointParentJointTag(EMCPJointTag* pJointTag,
                                           EMCPJointTag jointTag) = 0;

  virtual EMCPError GetJointGroundingState(EMCPGroundingState* pGroundingState,
                                           MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointGroundablePoints(
      float* pointsPostion, /*0xyz/1xyz */
      uint32_t* numberOfPoints, uint32_t* plowest_index,
      MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointGlobalRotation(float* x, float* y, float* z,
                                           float* w,
                                           MCPJointHandle_t ulJointHandle) = 0;

  virtual EMCPError GetJointGlobalPosition(float* x, float* y, float* z,
                                           MCPJointHandle_t ulJointHandle) = 0;
};
#define IMCPJoint_Version 0, 4

typedef uint64_t MCPAvatarHandle_t;
class IMCPAvatar {
 public:
  virtual EMCPError GetAvatarIndex(uint32_t* index,
                                   MCPAvatarHandle_t ulAvatarHandle) = 0;

  virtual EMCPError GetAvatarRootJoint(MCPJointHandle_t* pJointHandle,
                                       MCPAvatarHandle_t ulAvatarHandle) = 0;

  virtual EMCPError GetAvatarJoints(MCPJointHandle_t* pJointHandle,
                                    uint32_t* punSizeOfJointHandle,
                                    MCPAvatarHandle_t ulAvatarHandle) = 0;

  virtual EMCPError GetAvatarJointByName(const char* name,
                                         MCPJointHandle_t* pJointHandle,
                                         MCPAvatarHandle_t ulAvatarHandle) = 0;

  virtual EMCPError GetAvatarName(const char** ppStr,
                                  MCPAvatarHandle_t ulAvatarHandle) = 0;

  virtual EMCPError GetAvatarRigidBodies(MCPRigidBodyHandle_t* vRigidBodies,
                                         uint32_t* punSizeOfRigidBodies,
                                         MCPAvatarHandle_t ulAvatarHandle) = 0;

  virtual EMCPError GetAvatarJointHierarchy(const char** ppStr) = 0;

  virtual EMCPError GetAvatarPostureIndex(uint32_t* postureIndex,
                                          MCPAvatarHandle_t ulAvatarHandle) = 0;

  virtual EMCPError GetAvatarPostureTimeCode(
      uint32_t* hour, uint32_t* minute, uint32_t* second, uint32_t* frame,
      uint32_t* rate, MCPAvatarHandle_t ulAvatarHandle) = 0;

  virtual EMCPError GetAvatarPostureTime(uint32_t* hour, uint32_t* minute,
                                         uint32_t* second,
                                         uint32_t* millisecond,
                                         MCPAvatarHandle_t ulAvatarHandle) = 0;
  virtual EMCPError GetAvatarPosturePtpTime(uint32_t* second,
                                         uint32_t* nanosecond,
                                         MCPAvatarHandle_t ulAvatarHandle) = 0;
};
#define IMCPAvatar_Version 0, 5

typedef uint64_t MCPMarkerHandle_t;
class IMCPMarker {
 public:
  virtual EMCPError GetMarkerPosition(float* x, float* y, float* z,
                                      MCPMarkerHandle_t handle) = 0;
};
#define IMCPMarker_Version 0, 1

typedef uint64_t MCPPWRHandle_t;
class IMCPPWR {
 public:
  virtual EMCPError GetPWRId(uint32_t* id, MCPPWRHandle_t handle) = 0;
  virtual EMCPError GetPWRStatus(int* status, MCPPWRHandle_t handle) = 0;
  virtual EMCPError GetPWRPosition(float* x, float* y, float* z,
                                   MCPPWRHandle_t handle) = 0;
  virtual EMCPError GetPWRQuaternion(float* x, float* y, float* z, float* w,
                                     MCPPWRHandle_t handle) = 0;
};
#define IMCPPWR_Version 0, 1

typedef uint64_t MCPAliceBusHandle_t;
class IMCPAliceHub {
 public:
  virtual EMCPError GetSensorModuleList(MCPSensorModuleHandle_t* pHandles,
                                        uint32_t* nHandles) = 0;
  virtual EMCPError GetSensorModuleTimestamp(uint64_t* timestamp) = 0;
  virtual EMCPError GetMarkerList(MCPMarkerHandle_t* pHandles,
                                  uint32_t* nHandles) = 0;
  virtual EMCPError GetMarkerTimestamp(uint64_t* timestamp) = 0;
  virtual EMCPError GetRigidBodyList(MCPRigidBodyHandle_t* pHandles,
                                     uint32_t* nHandles) = 0;
  virtual EMCPError GetRigidBodyTimestamp(uint64_t* timestamp) = 0;
  virtual EMCPError GetPWRList(MCPPWRHandle_t* pHandles,
                               uint32_t* nHandles) = 0;
  virtual EMCPError GetPWRTimestamp(uint64_t* timestamp) = 0;
};
#define IMCPAliceHub_Version 0, 1

enum EStartCaptureFlag {
  StartCaptureFlag_EnablePtp  = 0x00000001,
};
enum EMCPCommand {
  CommandStartCapture,  //  CommandExtraLong_DeviceRadio, CommandExtraLong_Extra1 for EStartCaptureFlag [3/24/2023
                        // Brian.Wang]
  CommandStopCapture,  // EMCPCommandStopCatpureExtraFlag [3/24/2023 Brian.Wang]
  CommandZeroPosition,
  /*
   * [10/23/2023 Brian.Wang]
   * CommandExtraLong_Extra2 : EMCPCalibrateMotionFlag  default
   * CalibrateMotionFlag_AutoNextStep CommandExtraLong_Extra3 :
   * EMCPCalibrateMotionOperation
   */
  CommandCalibrateMotion,
  CommandStartRecored,  // const char * utf8str
  CommandStopRecored,
  CommandResumeOriginalPosture,
  CommandClearZeroMotionDrift,
  CommandResumeOriginalHandsPosture,
  CommandPilotSimulationDriving,  // CommandExtraLong_Extra1 == 0:
                                  // off,CommandExtraLong_Extra1 != 0: on
                                  // [11/5/2025 Brian.Wang]
};

enum EMCPCalibrateMotionFlag {
  CalibrateMotionFlag_AutoNextStep,
  CalibrateMotionFlag_ManualNextStep,
};

enum EMCPCalibrateMotionOperation {
  CalibrateMotionOperation_Next,
  CalibrateMotionOperation_Cancel,
};

enum EMCPCommandStopCatpureExtraFlag {
  StopCatpureExtraFlag_SensorsModulesPowerOff,
  StopCatpureExtraFlag_SensorsModulesHibernate,
};

enum EMCPCommandExtraLong {
  CommandExtraLong_DeviceRadio,
  CommandExtraLong_AvatarName,
  CommandExtraLong_Extra0 = CommandExtraLong_DeviceRadio,
  CommandExtraLong_Extra1,
  CommandExtraLong_Extra2,
  CommandExtraLong_Extra3,
};

enum EMCPCommandProgress {
  CommandProgress_CalibrateMotion,
};

enum EMCPRecoredFlag {
  RecoredFlag_AutoRecalculating = 0x00000001,
  RecoredFlag_AutoExportingBvh = 0x00000002,
};

typedef uint64_t MCPCommandHandle_t;
class IMCPCommand {
 public:
  virtual EMCPError CreateCommand(uint32_t cmd,
                                  MCPCommandHandle_t* handle_) = 0;

  virtual EMCPError SetCommandExtraFlags(uint32_t extraFlags,
                                         MCPCommandHandle_t handle_) = 0;

  virtual EMCPError SetCommandExtraLong(uint32_t extraLongIndex,
                                        intptr_t extraLong,
                                        MCPCommandHandle_t handle_) = 0;

  virtual EMCPError GetCommandResultMessage(const char** pMsg,
                                            MCPCommandHandle_t handle_) = 0;

  virtual EMCPError GetCommandResultCode(uint32_t* pResCode,
                                         MCPCommandHandle_t handle_) = 0;

  virtual EMCPError GetCommandProgress(uint32_t progress, intptr_t extra,
                                       MCPCommandHandle_t handle_) = 0;

  virtual EMCPError DestroyCommand(MCPCommandHandle_t handle_) = 0;

  virtual EMCPError DuplicateCommand(MCPCommandHandle_t* duplicateCmd,
                                     MCPCommandHandle_t handle_) = 0;

  virtual EMCPError AddCommandExtraLong(uint32_t extraLongIndex,
                                        intptr_t extraLong,
                                        MCPCommandHandle_t handle_) = 0;

  virtual EMCPError GetCommandExtraLong(uint32_t extraLongIndex,
                                        intptr_t* pExtraLong,
                                        MCPCommandHandle_t handle_) = 0;

  virtual EMCPError RemoveCommandExtraLong(uint32_t extraLongIndex,
                                           MCPCommandHandle_t handle_) = 0;

  virtual EMCPError GetCommandTag(uint32_t* pTag,
                                  MCPCommandHandle_t handle_) = 0;
};
#define IMCPCommand_Version 0, 3

enum EMCPCalibrateMotionProgressStep {
  CalibrateMotionProgressStep_Prepare,
  CalibrateMotionProgressStep_Countdown,
  CalibrateMotionProgressStep_Progress,
};
typedef uint64_t MCPCalibrateMotionProgressHandle_t;
class IMCPCalibrateMotionProgress {
 public:
  virtual EMCPError GetCalibrateMotionProgressCountOfSupportPoses(
      uint32_t* pCount, MCPCalibrateMotionProgressHandle_t handle_) = 0;

  virtual EMCPError GetCalibrateMotionProgressNameOfSupportPose(
      char* pName, uint32_t* pLenOfName, uint32_t index,
      MCPCalibrateMotionProgressHandle_t handle_) = 0;

  //  [2/15/2022 Brian.Wang]
  virtual EMCPError GetCalibrateMotionProgressStepOfPose(
      uint32_t* pStep, const char* name,
      MCPCalibrateMotionProgressHandle_t handle_) = 0;

  virtual EMCPError GetCalibrateMotionProgressCountdownOfPose(
      uint32_t* pCountdown, const char* name,
      MCPCalibrateMotionProgressHandle_t handle_) = 0;

  virtual EMCPError GetCalibrateMotionProgressProgressOfPose(
      uint32_t* pProgress, const char* name,
      MCPCalibrateMotionProgressHandle_t handle_) = 0;

  //  [2/15/2022 Brian.Wang]
  virtual EMCPError GetCalibrateMotionProgressStepOfCurrentPose(
      uint32_t* pStep, char* pName, uint32_t* pLenOfName,
      MCPCalibrateMotionProgressHandle_t handle_) = 0;

  virtual EMCPError GetCalibrateMotionProgressCountdownOfCurrentPose(
      uint32_t* pCountdown, char* pName, uint32_t* pLenOfName,
      MCPCalibrateMotionProgressHandle_t handle_) = 0;

  virtual EMCPError GetCalibrateMotionProgressProgressOfCurrentPose(
      uint32_t* pProgress, char* pName, uint32_t* pLenOfName,
      MCPCalibrateMotionProgressHandle_t handle_) = 0;
};
#define IMCPCalibrateMotionProgress_Version 0, 1
enum EMCPMasterStatus {
  MasterStatus_Online,
  MasterStatus_Offline,
};
typedef uint64_t MCPSystemHandle_t;
class IMCPSystem {
 public:
  virtual EMCPError GetMasterVersion(const char** pstr,
                                     MCPSystemHandle_t handle) = 0;
  virtual EMCPError GetMasterSerialNumber(const char** pstr,
                                          MCPSystemHandle_t handle) = 0;
  virtual EMCPError GetSensorModules(MCPSensorModuleHandle_t* pHandles,
                                     uint32_t* pLenOfHandles,
                                     MCPSystemHandle_t handle) = 0;
  virtual EMCPError GetMasterStatus(EMCPMasterStatus* masterStatus,
                                    MCPSystemHandle_t handle) = 0;
};
#define IMCPSystem_Version 0, 1

struct MCPEvent_Reserved_t {
  uint64_t reserved0;
  uint64_t reserved1;
  uint64_t reserved2;
  uint64_t reserved3;
  uint64_t reserved4;
  uint64_t reserved5;
};

struct MCPEvent_MotionData_t {
  MCPAvatarHandle_t avatarHandle;
};

struct MCPEvent_SystemError_t {
  EMCPError error;
  uint64_t info0;
};

struct MCPEvent_SensorModuleData_t {
  MCPSensorModuleHandle_t _sensorModuleHandle;
};

struct MCPEvent_TrackerData_t {
  MCPTrackerHandle_t _trackerHandle;
};

struct MCPEvent_MarkerData_t {
  MCPMarkerHandle_t _markerHandle;
};

struct MCPEvent_PWRData_t {
  MCPPWRHandle_t _pwrHandle;
};

enum EMCPNotify {
  Notify_RecordStarted,   // _notifyHandle : MCPRecordNotifyHandle_t [3/24/2023
                          // Brian.Wang]
  Notify_RecordStoped,    // _notifyHandle : MCPRecordNotifyHandle_t [3/24/2023
                          // Brian.Wang]
  Notify_RecordFinished,  // _notifyHandle : MCPRecordNotifyHandle_t [3/24/2023
                          // Brian.Wang]
  Notify_SystemUpdated,   // _notifyHandle : MCPSystemHandle_t [11/18/2024
                          // Brian.Wang]
};

struct MCPEvent_NotifyData_t {
  EMCPNotify _notify;
  uint64_t _notifyHandle;
};

enum EMCPReplay {
  MCPReplay_Response,
  MCPReplay_Running,
  MCPReplay_Result,
};

struct MCPEvent_CommandRespond_t {
  MCPCommandHandle_t _commandHandle;
  EMCPReplay _replay;
};

union MCPEventData_t {
  MCPEvent_Reserved_t reserved;

  MCPEvent_MotionData_t motionData;

  MCPEvent_SystemError_t systemError;

  MCPEvent_SensorModuleData_t sensorModuleData;

  MCPEvent_TrackerData_t trackerData;

  MCPEvent_CommandRespond_t commandRespond;

  MCPEvent_MarkerData_t markerData;
  MCPEvent_PWRData_t pwrData;

  MCPEvent_NotifyData_t notifyData;
};

enum EMCPEventType {
  MCPEvent_None = 0x00000000,
  MCPEvent_AvatarUpdated = 0x00000100,
  MCPEvent_RigidBodyUpdated = 0x00000200,
  MCPEvent_Error = 0x00000300,
  MCPEvent_SensorModulesUpdated = 0x00000400,
  MCPEvent_TrackerUpdated = 0x00000500,
  MCPEvent_CommandReply = 0x00000600,
  MCPEvent_Notify = 0x00000700,

  MCPEvent_AliceIMUUpdated = 0x00001000,
  MCPEvent_AliceRigidbodyUpdated = 0x00001001,
  MCPEvent_AliceTrackerUpdated = 0x00001002,
  MCPEvent_AliceMarkerUpdated = 0x000001003,
};

struct MCPEvent_t {
  uint32_t size;
  EMCPEventType eventType;
  double fTimestamp;  // timestamp since software start ( software timestamp )
                      // [1/12/2021 brian.wang]
  MCPEventData_t eventData;
};

enum EMCPBvhRotation {
  BvhRotation_XYZ = 0,
  BvhRotation_XZY = 1,
  BvhRotation_YXZ = 2,
  BvhRotation_YZX = 3,
  BvhRotation_ZXY = 4,
  BvhRotation_ZYX = 5,
};

enum EMCPBvhData {
  BvhDataType_String = 0,
  BvhDataType_BinaryWithOldFrameHeader = 1,
  BvhDataType_Binary = 2,
  BvhDataType_Mask_LegacyHumanHierarchy = 4,
};

enum EMCPBvhTransformation {
  BvhTransformation_Disable = 0,
  BvhTransformation_Enable = 1,
};

typedef uint64_t MCPSettingsHandle_t;
class IMCPSettings {
 public:
  virtual EMCPError CreateSettings(MCPSettingsHandle_t* pSettingsHandle) = 0;

  virtual EMCPError DestroySettings(MCPSettingsHandle_t ulSettingsHandle) = 0;

  virtual EMCPError SetSettingsUDP(uint16_t localPort,
                                   MCPSettingsHandle_t ulSettingsHandle) = 0;

  virtual EMCPError SetSettingsTCP(const char* serverIp, uint16_t serverPort,
                                   MCPSettingsHandle_t ulSettingsHandle) = 0;

  virtual EMCPError SetSettingsBvhRotation(
      EMCPBvhRotation bvhRotation, MCPSettingsHandle_t ulSettingsHandle) = 0;

  virtual EMCPError SetSettingsBvhTransformation(
      EMCPBvhTransformation bvhTransformation,
      MCPSettingsHandle_t ulSettingsHandle) = 0;

  virtual EMCPError SetSettingsBvhData(
      EMCPBvhData bvhData, MCPSettingsHandle_t ulSettingsHandle) = 0;

  virtual EMCPError SetSettingsCalcData(
      MCPSettingsHandle_t ulSettingsHandle) = 0;

  virtual EMCPError SetSettingsUDPServer(
      const char* serverIp, uint16_t serverPort,
      MCPSettingsHandle_t ulSettingsHandle) = 0;

  virtual EMCPError SetSettingsUDPEx(const char* localIp, uint16_t localPort,
                                     MCPSettingsHandle_t ulSettingsHandle) = 0;
};
#define IMCPSettings_Version 0, 1

enum EMCPUpVector {
  UpVector_XAxis = 1,
  UpVector_YAxis = 2,
  UpVector_ZAxis = 3
};
enum EMCPFrontVector { FrontVector_ParityEven = 1, FrontVector_ParityOdd = 2 };
enum EMCPCoordSystem { CoordSystem_RightHanded, CoordSystem_LeftHanded };
enum EMCPRotatingDirection {
  RotatingDirection_Clockwise,
  RotatingDirection_CounterClockwise,
};
enum EMCPPreDefinedRenderSettings {
  PreDefinedRenderSettings_Default,
  PreDefinedRenderSettings_UnrealEngine,
  PreDefinedRenderSettings_Unity3D,
  PreDefinedRenderSettings_Count,
};
enum EMCPUnit {
  Unit_Centimeter,
  Uint_Meter,
};

typedef uint64_t MCPRenderSettingsHandle_t;
class IMCPRenderSettings {
 public:
  virtual EMCPError CreateRenderSettings(
      MCPRenderSettingsHandle_t* pRenderSettings) = 0;

  virtual EMCPError GetPreDefRenderSettings(
      EMCPPreDefinedRenderSettings preDefinedRenderSettings,
      MCPRenderSettingsHandle_t* pRenderSettings) = 0;

  virtual EMCPError SetUpVector(EMCPUpVector upVector, int sign,
                                MCPRenderSettingsHandle_t renderSettings) = 0;
  virtual EMCPError GetUpVector(EMCPUpVector* pUpVector, int* sign,
                                MCPRenderSettingsHandle_t renderSettings) = 0;

  virtual EMCPError SetFrontVector(
      EMCPFrontVector frontVector, int sign,
      MCPRenderSettingsHandle_t renderSettings) = 0;
  virtual EMCPError GetFrontVector(
      EMCPFrontVector* pFrontVector, int* sign,
      MCPRenderSettingsHandle_t renderSettings) = 0;

  virtual EMCPError SetCoordSystem(
      EMCPCoordSystem coordSystem,
      MCPRenderSettingsHandle_t renderSettings) = 0;
  virtual EMCPError GetCoordSystem(
      EMCPCoordSystem* pCoordSystem,
      MCPRenderSettingsHandle_t renderSettings) = 0;

  virtual EMCPError SetRotatingDirection(
      EMCPRotatingDirection rotatingDirection,
      MCPRenderSettingsHandle_t renderSettings) = 0;
  virtual EMCPError GetRotatingDirection(
      EMCPRotatingDirection* pRotatingDirection,
      MCPRenderSettingsHandle_t renderSettings) = 0;

  virtual EMCPError SetUnit(EMCPUnit mcpUnit,
                            MCPRenderSettingsHandle_t renderSettings) = 0;
  virtual EMCPError GetUnit(EMCPUnit* mcpUnit,
                            MCPRenderSettingsHandle_t renderSettings) = 0;

  virtual EMCPError DestroyRenderSettings(
      MCPRenderSettingsHandle_t renderSettings) = 0;
};
#define IMCPRenderSettings_Version 0, 1

typedef void (*MCPEventHandleProc)(const MCPEvent_t* ev, void* custom);

typedef uint64_t MCPApplicationHandle_t;
class IMCPApplication {
 public:
  virtual EMCPError CreateApplication(
      MCPApplicationHandle_t* ulApplicationHandle) = 0;

  virtual EMCPError DestroyApplication(
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError SetApplicationSettings(
      MCPSettingsHandle_t ulSettingsHandle,
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError SetApplicationRenderSettings(
      MCPRenderSettingsHandle_t ulRenderSettings,
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError OpenApplication(
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError EnableApplicationCacheEvents(
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError DisableApplicationCacheEvents(
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError ApplicationCacheEventsIsEnabled(
      bool* isEnabled, MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError CloseApplication(
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError GetApplicationRigidBodies(
      MCPRigidBodyHandle_t* pRigidBodyHandle, /*[in, out, optional] */
      uint32_t* punRigidBodyHandleSize,       /*[in, out]*/
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError GetApplicationAvatars(
      MCPAvatarHandle_t* pAvatarHandle, /*[in, out, optional] */
      uint32_t* punAvatarHandle,        /*[in, out]*/
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError PollApplicationNextEvent(
      MCPEvent_t* pEvent /* [in, out,  optional]*/,
      uint32_t* punSizeOfEvent, /* [in, out] */
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError GetApplicationSensorModules(
      MCPSensorModuleHandle_t* pSensorModuleHandle, /*[in, out, optional] */
      uint32_t* punSensorModuleHandle,              /*[in, out]*/
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError GetApplicationTrackers(
      MCPTrackerHandle_t* pTrackerHandle, /*[in, out, optional] */
      uint32_t* punTrackerHandle,         /*[in, out]*/
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError QueuedServerCommand(
      MCPCommandHandle_t cmdHandle, /*[in]*/
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError RegisterEventHandler(
      MCPEventHandleProc eventHandleProc, intptr_t userData,
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError UnregisterEventHandler(
      MCPEventHandleProc eventHandleProc, intptr_t* userData,
      MCPApplicationHandle_t ulApplicationHandle) = 0;

  virtual EMCPError GetAppplicationSystem(
      MCPSystemHandle_t* pSystemHandle,
      MCPApplicationHandle_t ulApplicationHandle) = 0;
};
#define IMCPApplication_Version 0, 4

typedef uint64_t MCPRecordNotifyHandle_t;
class IMCPRecordNotify {
 public:
  virtual EMCPError DuplicateRecordNotify(
      MCPRecordNotifyHandle_t* duplicatedRecordNotifyHandle,
      MCPRecordNotifyHandle_t recordNotifyHandle) = 0;

  virtual EMCPError RecordNotifyGetTakeName(
      const char** takeName, MCPRecordNotifyHandle_t recordNotifyHandle) = 0;

  virtual EMCPError RecordNotifyGetTakePath(
      const char** takePath, MCPRecordNotifyHandle_t recordNotifyHandle) = 0;

  virtual EMCPError RecordNotifyGetTakeSaveDir(
      const char** takeSaveDir, MCPRecordNotifyHandle_t recordNotifyHandle) = 0;

  virtual EMCPError RecordNotifyGetTakeFileSuffix(
      const char** takeFileSuffix,
      MCPRecordNotifyHandle_t recordNotifyHandle) = 0;

  virtual EMCPError DestroyRecordNotify(
      MCPRecordNotifyHandle_t recordNotifyHandle) = 0;
};
#define IMCPRecordNotify_Version 0, 1

enum EMCPRobotJointType {
  JointLeftShoulder_Pitch,
  JointLeftShoulder_Roll,
  JointLeftShoulder_Yaw,
  JointLeftElbow,
  JointLeftWrist_Yaw,
  JointLeftWrist_Roll,
  JointLeftWrist_Pitch,

  JointRightShoulder_Pitch,
  JointRightShoulder_Roll,
  JointRightShoulder_Yaw,
  JointRightElbow,
  JointRightWrist_Yaw,
  JointRightWrist_Roll,
  JointRightWrist_Pitch,

  JointLeftHip_Yaw,
  JointLeftHip_Pitch,
  JointLeftHip_Roll,
  JointLeftKnee,
  JointLeftAnkle_Pitch,
  JointLeftAnkle_Roll,

  JointRightHip_Yaw,
  JointRightHip_Pitch,
  JointRightHip_Roll,
  JointRightKnee,
  JointRightAnkle_Pitch,
  JointRightAnkle_Roll,

  JointSpine_Yaw,
  JointSpine_Roll,
  JointSpine_Pitch,

  JointHead_Yaw,
  JointHead_Roll,
  JointHead_Pitch,

  JointCount,
};

typedef uint64_t MCPRobotHandle_t;
class IMCPRobot {
 public:
  virtual EMCPError CreateRobot(const char* jsonConfigStr,
                                MCPRobotHandle_t* pHandle) = 0;
  virtual EMCPError SetRobotFPS(int fps, MCPRobotHandle_t handle) = 0;
  virtual EMCPError UpdateRobot(MocapApi::MCPAvatarHandle_t avatarHandle,
                                MCPRobotHandle_t handle) = 0;
  virtual EMCPError GetRobotRawJointAngle(EMCPRobotJointType jointType,
                                          float* value,
                                          MCPRobotHandle_t handle) = 0;
  virtual EMCPError GetRobotRetargetJointAngle(const char* jointName,
                                               float* value,
                                               MCPRobotHandle_t handle) = 0;
  virtual EMCPError GetRobotRosFrameJson(const char** jsonStr, bool compress,
                                         MCPRobotHandle_t handle) = 0;
  virtual EMCPError GetRobotRootRotation(float* x, float* y, float* z, float* w,
                                         MCPRobotHandle_t handle) = 0;
  virtual EMCPError GetRobotRootPosition(float* x, float* y, float* z,
                                         MCPRobotHandle_t handle) = 0;
  virtual EMCPError DestroyRobot(MCPRobotHandle_t handle) = 0;

  virtual EMCPError RunRobotStep(MCPRobotHandle_t handle) = 0;

  virtual EMCPError RunRobotStep1(float fixedDelta,
                                  MCPRobotHandle_t handle) = 0;

  virtual EMCPError GetRobotSlideSpeed(float* value,
                                       MCPRobotHandle_t handle) = 0;

  virtual EMCPError GetRobotSlideHeight(float* value,
                                        MCPRobotHandle_t handle) = 0;
};
#define IMCPRobot_Version 0, 1

MCP_INTERFACE EMCPError MCP_CALLTYPE
MCPGetGenericInterface(const char* pchInterfaceVersion, void** ppInterface);

MCP_INTERFACE void MCP_CALLTYPE MCPGetMocapApiVersion(uint32_t* major,
                                                      uint32_t* minor,
                                                      uint32_t* build,
                                                      uint32_t* revision);

MCP_INTERFACE const char* MCP_CALLTYPE MCPGetMocapApiVersionString(void);
}  // namespace MocapApi
#endif  // end _NOITOM_MOCAPAPI_H [10/30/2020 brian.wang]