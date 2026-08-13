#include "mcp_joint.h"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <unordered_map>
#include <unordered_set>
#include "posture_calc.h"

namespace MocapApi {

// template<typename _Type>
// _Type d2r(_Type i_) {
//     return static_cast<_Type>(i_ / 180.0f * EIGEN_PI);
// }
namespace AxisStudio {
enum class EBoneID : int {
  kInvalidBone = -1,
  kHips,                    // 0
  kRightUpLeg,              // 1
  kRightLeg,                // 2
  kRightFoot,               // 3
  kLeftUpLeg,               // 4
  kLeftLeg,                 // 5
  kLeftFoot,                // 6
  kRightShoulder,           // 7
  kRightArm,                // 8
  kRightForeArm,            // 9
  kRightHand,               // 10
  kLeftShoulder,            // 11
  kLeftArm,                 // 12
  kLeftForeArm,             // 13
  kLeftHand,                // 14
  kHead,                    // 15
  kNeck,                    // 16
  kSpine3,                  // 17
  kSpine2,                  // 18
  kSpine1,                  // 19
  kSpine,                   // 20
  kRightToeBase,            // 21
  kLeftToeBase,             // 22
  kRightFingerBase,         // 23
  kRightInHandThumb,        // 24
  kRightHandThumb1,         // 25
  kRightHandThumb2,         // 26
  kRightHandThumb3,         // 27
  kRightHandThumb4,         // 28
  kRightInHandIndex,        // 29
  kRightHandIndex1,         // 30
  kRightHandIndex2,         // 31
  kRightHandIndex3,         // 32
  kRightHandIndex4,         // 33
  kRightInHandMiddle,       // 34
  kRightHandMiddle1,        // 35
  kRightHandMiddle2,        // 36
  kRightHandMiddle3,        // 37
  kRightHandMiddle4,        // 38
  kRightInHandRing,         // 39
  kRightHandRing1,          // 40
  kRightHandRing2,          // 41
  kRightHandRing3,          // 42
  kRightHandRing4,          // 43
  kRightInHandPinky,        // 44
  kRightHandPinky1,         // 45
  kRightHandPinky2,         // 46
  kRightHandPinky3,         // 47
  kRightHandPinky4,         // 48
  kRightInHandExtraFinger,  // 49
  kRightHandExtraFinger1,   // 50
  kRightHandExtraFinger2,   // 51
  kRightHandExtraFinger3,   // 52
  kRightHandExtraFinger4,   // 53
  kLeftFingerBase,          // 54
  kLeftInHandThumb,         // 55
  kLeftHandThumb1,          // 56
  kLeftHandThumb2,          // 57
  kLeftHandThumb3,          // 58
  kLeftHandThumb4,          // 59
  kLeftInHandIndex,         // 60
  kLeftHandIndex1,          // 61
  kLeftHandIndex2,          // 62
  kLeftHandIndex3,          // 63
  kLeftHandIndex4,          // 64
  kLeftInHandMiddle,        // 65
  kLeftHandMiddle1,         // 66
  kLeftHandMiddle2,         // 67
  kLeftHandMiddle3,         // 68
  kLeftHandMiddle4,         // 69
  kLeftInHandRing,          // 70
  kLeftHandRing1,           // 71
  kLeftHandRing2,           // 72
  kLeftHandRing3,           // 73
  kLeftHandRing4,           // 74
  kLeftInHandPinky,         // 75
  kLeftHandPinky1,          // 76
  kLeftHandPinky2,          // 77
  kLeftHandPinky3,          // 78
  kLeftHandPinky4,          // 79
  kLeftInHandExtraFinger,   // 80
  kLeftHandExtraFinger1,    // 81
  kLeftHandExtraFinger2,    // 82
  kLeftHandExtraFinger3,    // 83
  kLeftHandExtraFinger4,    // 84
  kRightInFootThumb,        // 85
  kRightFootThumb1,         // 86
  kRightFootThumb2,         // 87
  kRightFootThumb3,         // 88
  kRightFootThumb4,         // 89
  kRightInFootIndex,        // 90
  kRightFootIndex1,         // 91
  kRightFootIndex2,         // 92
  kRightFootIndex3,         // 93
  kRightFootIndex4,         // 94
  kRightInFootMiddle,       // 95
  kRightFootMiddle1,        // 96
  kRightFootMiddle2,        // 97
  kRightFootMiddle3,        // 98
  kRightFootMiddle4,        // 99
  kRightInFootRing,         // 100
  kRightFootRing1,          // 101
  kRightFootRing2,          // 102
  kRightFootRing3,          // 103
  kRightFootRing4,          // 104
  kRightInFootPinky,        // 105
  kRightFootPinky1,         // 106
  kRightFootPinky2,         // 107
  kRightFootPinky3,         // 108
  kRightFootPinky4,         // 109
  kRightInFootExtraFinger,  // 110
  kRightFootExtraFinger1,   // 111
  kRightFootExtraFinger2,   // 112
  kRightFootExtraFinger3,   // 113
  kRightFootExtraFinger4,   // 114
  kLeftInFootThumb,         // 115
  kLeftFootThumb1,          // 116
  kLeftFootThumb2,          // 117
  kLeftFootThumb3,          // 118
  kLeftFootThumb4,          // 119
  kLeftInFootIndex,         // 120
  kLeftFootIndex1,          // 121
  kLeftFootIndex2,          // 122
  kLeftFootIndex3,          // 123
  kLeftFootIndex4,          // 124
  kLeftInFootMiddle,        // 125
  kLeftFootMiddle1,         // 126
  kLeftFootMiddle2,         // 127
  kLeftFootMiddle3,         // 128
  kLeftFootMiddle4,         // 129
  kLeftInFootRing,          // 130
  kLeftFootRing1,           // 131
  kLeftFootRing2,           // 132
  kLeftFootRing3,           // 133
  kLeftFootRing4,           // 134
  kLeftInFootPinky,         // 135
  kLeftFootPinky1,          // 136
  kLeftFootPinky2,          // 137
  kLeftFootPinky3,          // 138
  kLeftFootPinky4,          // 139
  kLeftInFootExtraFinger,   // 140
  kLeftFootExtraFinger1,    // 141
  kLeftFootExtraFinger2,    // 142
  kLeftFootExtraFinger3,    // 143
  kLeftFootExtraFinger4,    // 144
  kNeck1,                   // 145
  kNeck2,                   // 146
  kNeck3,                   // 147
  kNeck4,                   // 148
  kNeck5,                   // 149
  kNeck6,                   // 150
  kNeck7,                   // 151
  kNeck8,                   // 152
  kNeck9,                   // 153
  kSpine4,                  // 154
  kSpine5,                  // 155
  kSpine6,                  // 156
  kSpine7,                  // 157
  kSpine8,                  // 158
  kSpine9,                  // 159
  kProps0,                  // 160
  kProps1,                  // 161
  kProps2,                  // 162
  kProps3,                  // 163
  kProps4,                  // 164
  kRightShoulderExtra,      // 165
  kLeftShoulderExtra,       // 166
  kBonesCount
};
}

CMCPJoint::CMCPJoint(EMCPJointTag joint)
    : _joint(joint),
      _children(),
      _handle(0),
      _settings(),
      _jointOffset(std::numeric_limits<std::size_t>::max()),
      _bvhFrame(),
      _sensorModule(),
      _bodyPart() {}

CMCPJoint::~CMCPJoint() {}

void CMCPJoint::addChild(std::shared_ptr<CMCPJoint> childJoint) {
  _children.push_back(childJoint);
}

void CMCPJoint::setJointOffset(std::size_t offset_) { _jointOffset = offset_; }

void CMCPJoint::update(std::shared_ptr<bvh::PackageBase> bvhFrame) {
  _bvhFrame = bvhFrame;
}
void CMCPJoint::update(std::shared_ptr<PostureCache> postureCache){
  _postureCache = std::move(postureCache);
}

namespace {
bool needCreateSensorModule(const calc::Package& package_) {
  return package_.test(calc::Package::kSensorModulePosture) ||
         package_.test(calc::Package::kSensorModuleAngularVelocity) ||
         package_.test(calc::Package::kSensorModuleAcceleratedVelocity);
}
}  // namespace

void CMCPJoint::update(calc::Package::iterator iter,
                       std::shared_ptr<const calc::Package> calc_) {
  if (nullptr == _bodyPart) {
    _bodyPart = std::make_shared<CMCPBodyPart>();
  }
  _bodyPart->update(iter, calc_);
  if (needCreateSensorModule(*calc_)) {
    if (nullptr == _sensorModule) {
      _sensorModule = std::make_shared<CMCPSensorModule>();
    }
    _sensorModule->updatePosture(iter, calc_);
  }
}

void CMCPJoint::setSettings(std::shared_ptr<const CMCPSettings> settings) {
  _settings = settings;
}

EMCPError CMCPJoint::getLocalRotationByEuler(float* x, float* y, float* z) {
  if (nullptr != _postureCache) {
    std::size_t motion_data_offset = _postureCache->package()->hasTransformation(_joint)
                                         ? (_jointOffset * 6 + 3)
                                         : (_jointOffset * 3 + 3);
    *x = _postureCache->package()->motionData()[motion_data_offset++];
    *y = _postureCache->package()->motionData()[motion_data_offset++];
    *z = _postureCache->package()->motionData()[motion_data_offset];
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}
EMCPError CMCPJoint::getLocalRotation(float* x, float* y, float* z, float* w) {
  assert(nullptr != _eulerToQuat);
  float x_, y_, z_;
  auto er = getLocalRotationByEuler(&x_, &y_, &z_);
  if (er == Error_None) {
    if((*_eulerToQuat)(x_, y_, z_, x, y, z, w)){
      return Error_None;
    } else{
      er = Error_NotSupported;
    }
  }
  return er;
}
EMCPError CMCPJoint::getGlobalRotation(float* x, float* y, float* z, float* w) {
  if (nullptr != _postureCache){
    return _postureCache->getGlobalRotation(x, y, z, w, _joint);
  } else {
    return Error_NoneMessage;
  }
}
EMCPError CMCPJoint::getGlobalPosition(float* x, float* y, float* z) {
  if (nullptr != _postureCache){
    return _postureCache->getGlobalPosition(x,y,z, _joint);
  } else{
    return Error_NoneMessage;
  }
}
EMCPError CMCPJoint::getLocalTransformation(float* x, float* y, float* z) {
  if (nullptr != _postureCache) {
    if (_postureCache->package()->hasTransformation(_joint)) {
      auto motion_data_offset = _jointOffset * 6;

      *x = _postureCache->package()->motionData()[motion_data_offset++];
      *y = _postureCache->package()->motionData()[motion_data_offset++];
      *z = _postureCache->package()->motionData()[motion_data_offset];

      if ((*_coordinateSystem)(*x, *y, *z)) {
        return Error_None;
      } else {
        return Error_NotSupported;
      }
    } else {
      return Error_WithoutTransformation;
    }
  } else {
    return Error_NoneMessage;
  }
}

MCPJointHandle_t CMCPJoint::handle() {
  if (_handle != 0) {
    return _handle;
  } else {
    return (_handle = Manager::get()->insert(weak_from_this()));
  }
}

EMCPError CMCPJoint::getName(const char** ppstrName) {
  assert(nullptr != ppstrName);

  *ppstrName = bvh::kJoints[_joint].data();
  return Error_None;
}

EMCPError CMCPJoint::getChildren(MCPJointHandle_t* pJointHandle,
                                 uint32_t* punJointHandle) {
  assert(nullptr != punJointHandle);
  EMCPError error = Error_None;
  if (nullptr == pJointHandle) {
    if (*punJointHandle == 0) {
      *punJointHandle = static_cast<uint32_t>(_children.size());
    } else {
      error = Error_InvalidParameter;
    }
  } else if (*punJointHandle >= _children.size()) {
    *punJointHandle = static_cast<uint32_t>(_children.size());
    for (auto& child_ : _children) {
      *pJointHandle = child_->handle();
      ++pJointHandle;
    }
  } else {
    error = Error_InsufficientBuffer;
  }

  return error;
}

void CMCPJoint::setBvhEuler2Quat(std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat) {
  _eulerToQuat = bvhEuler2Quat;
}

void CMCPJoint::setCoordinateSystem(
    std::shared_ptr<CoordinateSystem> coordinateSystem) {
  _coordinateSystem = coordinateSystem;
}

EMCPError CMCPJoint::getBodyPart(MCPBodyPartHandle_t* pBodyPartHandle) {
  if (_bodyPart) {
    *pBodyPartHandle = _bodyPart->handle();
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPJoint::getSensorModule(
    MCPSensorModuleHandle_t* pSensorModuleHandle) {
  if (_sensorModule) {
    *pSensorModuleHandle = CMCPSensorModule::Manager::get()->handle(_sensorModule);
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}
void CMCPJoint::setGrounding(bool grounding) {
  _grounding = std::make_unique<bool>(grounding);
}

void CMCPJoint::setContactPointData(
    int index, std::shared_ptr<const bvh::Package_V2> bvhFrame) {
  if (nullptr != _postureCache->package() && bvhFrame != nullptr) {
    assert(bvhFrame == _postureCache->package());
    _contactPointDataIndex = std::make_unique<int>(index);
  } else {
    _contactPointDataIndex = nullptr;
  }
}

EMCPError CMCPJoint::getGroundingState(EMCPGroundingState* pGroundingState) {
  if (nullptr != _grounding) {
    if (nullptr != pGroundingState) {
      if (*_grounding) {
        *pGroundingState = EMCPGroundingState::GroundingState_Grounding;
      } else {
        *pGroundingState = EMCPGroundingState::GroundingState_Flying;
      }
      return Error_None;
    } else {
      return Error_InvalidParameter;
    }
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPJoint::getGroundablePoints(float* pointsPostion, /*0xyz/1xyz */
                                         uint32_t* numberOfBuffer,
                                         uint32_t* plowest_index) {
  if (nullptr != _contactPointDataIndex) {
    const auto& groundablePointsData =
        std::static_pointer_cast<const bvh::Package_V2>(_postureCache->package())
            ->groundablePoints()[*_contactPointDataIndex];
    if (nullptr == pointsPostion) {
      if (nullptr != numberOfBuffer) {
        *numberOfBuffer = 3 * 10;
        if (nullptr != plowest_index) {
          *plowest_index = groundablePointsData.lowest_index;
        }
        return Error_None;
      } else {
        return Error_InvalidParameter;
      }
    } else if (nullptr != numberOfBuffer) {
      if (*numberOfBuffer >= 3 * 10) {
        *numberOfBuffer = 3 * 10;
        if (nullptr != plowest_index) {
          *plowest_index = groundablePointsData.lowest_index;
        }
        ::memcpy(pointsPostion, groundablePointsData.points,
                 sizeof(float) * 3 * 10);
        return Error_None;
      } else {
        return Error_InsufficientBuffer;
      }
    } else {
      return Error_InvalidParameter;
    }
  } else {
    return Error_NoneMessage;
  }
}

EMCPJointTag CMCPJoint::fromStudio(int joint) {
  static const std::unordered_map<int, EMCPJointTag> kJoints = {
#define ITEM(name)                                      \
  {static_cast<int>(AxisStudio::EBoneID::k##name), \
   EMCPJointTag::JointTag_##name}
      ITEM(Hips),
      ITEM(RightUpLeg),
      ITEM(RightLeg),
      ITEM(RightFoot),
      ITEM(LeftUpLeg),
      ITEM(LeftLeg),
      ITEM(LeftFoot),
      ITEM(Spine),
      ITEM(Spine1),
      ITEM(Spine2),
      ITEM(Neck),
      ITEM(Neck1),
      ITEM(Head),
      ITEM(RightShoulder),
      ITEM(RightArm),
      ITEM(RightForeArm),
      ITEM(RightHand),
      ITEM(RightHandThumb1),
      ITEM(RightHandThumb2),
      ITEM(RightHandThumb3),
      ITEM(RightInHandIndex),
      ITEM(RightHandIndex1),
      ITEM(RightHandIndex2),
      ITEM(RightHandIndex3),
      ITEM(RightInHandMiddle),
      ITEM(RightHandMiddle1),
      ITEM(RightHandMiddle2),
      ITEM(RightHandMiddle3),
      ITEM(RightInHandRing),
      ITEM(RightHandRing1),
      ITEM(RightHandRing2),
      ITEM(RightHandRing3),
      ITEM(RightInHandPinky),
      ITEM(RightHandPinky1),
      ITEM(RightHandPinky2),
      ITEM(RightHandPinky3),
      ITEM(LeftShoulder),
      ITEM(LeftArm),
      ITEM(LeftForeArm),
      ITEM(LeftHand),
      ITEM(LeftHandThumb1),
      ITEM(LeftHandThumb2),
      ITEM(LeftHandThumb3),
      ITEM(LeftInHandIndex),
      ITEM(LeftHandIndex1),
      ITEM(LeftHandIndex2),
      ITEM(LeftHandIndex3),
      ITEM(LeftInHandMiddle),
      ITEM(LeftHandMiddle1),
      ITEM(LeftHandMiddle2),
      ITEM(LeftHandMiddle3),
      ITEM(LeftInHandRing),
      ITEM(LeftHandRing1),
      ITEM(LeftHandRing2),
      ITEM(LeftHandRing3),
      ITEM(LeftInHandPinky),
      ITEM(LeftHandPinky1),
      ITEM(LeftHandPinky2),
      ITEM(LeftHandPinky3),
      ITEM(Spine3),
#undef ITEM
  };
  auto iter = kJoints.find(joint);
  if (iter != kJoints.end()) {
    return iter->second;
  } else {
    return EMCPJointTag::JointTag_Invalid;
  }
}

CMCPJoint::Manager::Manager() {}

CMCPJoint::Manager::~Manager() {}

CMCPJoint::Manager* CMCPJoint::Manager::get() {
  static Manager sManager;
  return &sManager;
}

EMCPError CMCPJoint::Manager::GetJointLocalRotationByEuler(
    float* x, float* y, float* z, MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle,
             [&](auto obj) { return obj->getLocalRotationByEuler(x, y, z); });
}

EMCPError CMCPJoint::Manager::GetJointName(const char** ppstrName,
                                           MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle, [&](auto obj) { return obj->getName(ppstrName); });
}

EMCPError CMCPJoint::Manager::GetJointLocalRotation(
    float* x, float* y, float* z, float* w, MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle,
             [&](auto obj) { return obj->getLocalRotation(x, y, z, w); });
}

EMCPError CMCPJoint::Manager::GetJointLocalPosition(
    float* x, float* y, float* z, MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle,
             [&](auto obj) { return obj->getLocalTransformation(x, y, z); });
}

EMCPError CMCPJoint::Manager::GetJointDefaultLocalPosition(
    float* x, float* y, float* z, MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle, [](auto /*obj*/) {
    assert(false);
    return Error_NotSupported;
  });
}

EMCPError CMCPJoint::Manager::GetJointChild(MCPJointHandle_t* pJointHandle,
                                            uint32_t* punJointHandle,
                                            MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle, [&](auto obj) {
    return obj->getChildren(pJointHandle, punJointHandle);
  });
}

EMCPError CMCPJoint::Manager::GetJointBodyPart(
    MCPBodyPartHandle_t* pBodyPartHandle, MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle,
             [&](auto obj) { return obj->getBodyPart(pBodyPartHandle); });
}

EMCPError CMCPJoint::Manager::GetJointSensorModule(
    MCPSensorModuleHandle_t* pSensorModuleHandle,
    MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle, [&](auto obj) {
    return obj->getSensorModule(pSensorModuleHandle);
  });
}

EMCPError CMCPJoint::Manager::GetJointTag(EMCPJointTag* pJointTag,
                                          MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle, [&](auto obj) {
    assert(nullptr != pJointTag);
    *pJointTag = obj->_joint;
    return Error_None;
  });
}

EMCPError CMCPJoint::Manager::GetJointNameByTag(const char** ppn,
                                                EMCPJointTag jointTag) {
  if (jointTag >= 0 && jointTag < JointTag_JointsCount) {
    *ppn = bvh::kJoints[jointTag].c_str();
    return Error_None;
  } else {
    return Error_InvalidParameter;
  }
}

namespace {
EMCPError CopyChildJointTag(const std::vector<EMCPJointTag>& from,
                            EMCPJointTag* pJointTag, uint32_t* pCount) {
  assert(nullptr != pCount);
  if ((*pCount > 0) && (nullptr != pJointTag)) {
    if (*pCount >= from.size()) {
      if (nullptr != pJointTag) {
        ::memcpy(pJointTag, from.data(), sizeof(EMCPJointTag) * from.size());
        return Error_None;
      } else {
        return Error_InvalidParameter;
      }
    } else {
      return Error_InsufficientBuffer;
    }
  } else if (nullptr == pJointTag && *pCount == 0) {
    *pCount = static_cast<uint32_t>(from.size());
    return Error_None;
  } else {
    return Error_InvalidParameter;
  }
}

EMCPError GetJointChildJointTagNotInHierarchy(EMCPJointTag* pJointTag,
                                              uint32_t* pCount,
                                              EMCPJointTag jointTag) {
  if ((jointTag >= 0) && (jointTag < JointTag_JointsCount)) {
    if (nullptr == pJointTag && *pCount == 0) {
      *pCount = 0;
      return Error_None;
    } else if (nullptr != pJointTag && *pCount >= 0) {
      *pCount = 0;
      return Error_None;
    } else {
      return Error_InvalidParameter;
    }
  } else {
    return Error_InvalidParameter;
  }
}
}  // namespace

EMCPError CMCPJoint::Manager::GetJointChildJointTag(EMCPJointTag* pJointTag,
                                                    uint32_t* pCount,
                                                    EMCPJointTag jointTag) {
  if (nullptr != pCount) {
    auto iter = bvh::kHierarchy.find(jointTag);
    if (iter != bvh::kHierarchy.end()) {
      return CopyChildJointTag(iter->second, pJointTag, pCount);
    } else {
      return GetJointChildJointTagNotInHierarchy(pJointTag, pCount, jointTag);
    }
  } else {
    return Error_InvalidParameter;
  }
}

namespace {
std::map<EMCPJointTag, EMCPJointTag> flip_hierarchy() {
  std::map<EMCPJointTag, EMCPJointTag> r;
  for (auto& p : bvh::kHierarchy) {
    for (auto j : p.second) {
      auto iter = r.find(j);
      if (iter == r.end()) {
        r.emplace(j, p.first);
      }
    }
  }
  return std::move(r);
}
}  // namespace

EMCPError CMCPJoint::Manager::GetJointParentJointTag(EMCPJointTag* pJointTag,
                                                     EMCPJointTag jointTag) {
  static const auto kFlipHierarchy = flip_hierarchy();
  auto iter = kFlipHierarchy.find(jointTag);
  if (iter != kFlipHierarchy.end()) {
    assert(nullptr != pJointTag);
    *pJointTag = iter->second;
    return Error_None;
  } else {
    if (jointTag == JointTag_Hips) {
      *pJointTag = JointTag_Invalid;
      return Error_None;
    } else {
      return Error_InvalidParameter;
    }
  }
}
EMCPError CMCPJoint::Manager::GetJointGroundingState(
    EMCPGroundingState* pGroundingState, MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle,
             [&](auto obj) { return obj->getGroundingState(pGroundingState); });
}

EMCPError CMCPJoint::Manager::GetJointGroundablePoints(
    float* pointsPostion, /*0xyz/1xyz */
    uint32_t* numberOfPoints, uint32_t* plowest_index,
    MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle, [&](auto obj) {
    return obj->getGroundablePoints(pointsPostion, numberOfPoints,
                                    plowest_index);
  });
}
EMCPError CMCPJoint::Manager::GetJointGlobalRotation(
    float* x, float* y, float* z, float* w, MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle,
             [&](auto obj) { return obj->getGlobalRotation(x, y, z, w); });
}

EMCPError CMCPJoint::Manager::GetJointGlobalPosition(
    float* x, float* y, float* z, MCPJointHandle_t ulJointHandle) {
  return run(ulJointHandle,
             [&](auto obj) { return obj->getGlobalPosition(x, y, z); });
}
}  // namespace MocapApi
