#include "mcp_avatar.h"
#include <cassert>
#include <algorithm>
#include <vector>
#include <map>
#include <array>
#include <sstream>
#include <cstring>
#include "bvh.h"
#include "timecode_dec.h"

namespace MocapApi {

namespace {
const DataVersion kV2_0_1_0(2, 0, 1, 0);
const DataVersion kV2_1_0_3(2, 1, 0, 3);
const DataVersion kV2_0_0_1(2, 0, 0, 1);
}
CMCPAvatar::CMCPAvatar(std::shared_ptr<const CMCPSettings> settings)
  : _handle(0)
  , _vJoints()
  , _bvhFrame(nullptr)
  , _calcFrame(nullptr)
  , _settings(settings)
  , _coordinateSystem() {
  init();
}

CMCPAvatar::~CMCPAvatar() { }

void CMCPAvatar::setBvhEuler2Quat(std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat) {
  _postureCacheBuilder->setBvhEuler2Quat(bvhEuler2Quat);
  for ( auto joint : _vJoints ) {
    joint->setBvhEuler2Quat(bvhEuler2Quat);
  }
}

void CMCPAvatar::setCoordinateSystem(std::shared_ptr<CoordinateSystem> coordinateSystem) {
  _coordinateSystem = coordinateSystem;
  _postureCacheBuilder->setCoordinateSystem(coordinateSystem);
  for ( auto joint : _vJoints ) {
    joint->setCoordinateSystem(coordinateSystem);
  }

  for ( auto & rigidBody : _rigidBodies ) {
    rigidBody.second->setCoordinateSystem(coordinateSystem);
  }
}

EMCPError CMCPAvatar::getJoints(MCPJointHandle_t * pJointHandle, uint32_t * punJointHandle) {
  assert(nullptr != punJointHandle);

  EMCPError error = Error_None;
  if ( nullptr == pJointHandle ) {
    if ( *punJointHandle == 0 ) {
      *punJointHandle = static_cast<uint32_t>(_vJoints.size());
    } else {
      error = Error_InvalidParameter;
    }
  } else if ( *punJointHandle >= _vJoints.size() ) {
    *punJointHandle = static_cast<uint32_t>(_vJoints.size());
    for ( auto & joint : _vJoints ) {
      *pJointHandle = joint->handle();
      ++pJointHandle;
    }
  } else {
    error = Error_InsufficientBuffer;
  }
  return error;
}

EMCPError CMCPAvatar::getRootJoint(MCPJointHandle_t * pJointHandle) {
  assert(nullptr != pJointHandle);

  auto joint = _vJoints.front();
  *pJointHandle = joint->handle();

  return Error_None;
}

EMCPError CMCPAvatar::getJointByName(const char * name, MCPJointHandle_t * pJointHandle) {
  auto iter = std::find_if(_vJoints.begin(), _vJoints.end(),
    [this, name] (JointPtr & jointPtr) {
    const char * name_ = nullptr;
    jointPtr->getName(&name_);
    return 0 == std::strcmp(name_, name);
  });
  if ( iter != _vJoints.end() ) {
    assert(nullptr != pJointHandle);
    *pJointHandle = (*iter)->handle();
    return Error_None;
  } else {
    return Error_JointNotFound;
  }
}

EMCPError CMCPAvatar::getIndex(uint32_t * index) {
  assert(nullptr != index);
  if ( nullptr != _bvhFrame ) {
    *index = _bvhFrame->avatarIndex();
    return Error_None;
  } else if ( nullptr != _calcFrame ) {
    *index = _calcFrame->avatarIndex();
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPAvatar::getName(const char ** ppstrName) {
  assert(nullptr != ppstrName);
  if ( nullptr != _bvhFrame ) {
    *ppstrName = _bvhFrame->avatarName();
    return Error_None;
  } else if ( nullptr != _calcFrame ) {
    *ppstrName = _calcFrame->avatarName();
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}

EMCPError CMCPAvatar::getRigidBodies(MCPRigidBodyHandle_t * pRigidBodies, uint32_t * punRigidBodies) {
  assert(nullptr != punRigidBodies);

  if ( nullptr != pRigidBodies ) {
    if ( *punRigidBodies < _rigidBodies.size() ) {
      return Error_InvalidParameter;
    } else {
      *punRigidBodies = static_cast<uint32_t>(_rigidBodies.size());
      for ( auto rb : _rigidBodies ) {
        *pRigidBodies = rb.second->handle();
        ++pRigidBodies;
      }
      return Error_None;
    }
  } else if ( *punRigidBodies == 0 ) {
    *punRigidBodies = static_cast<uint32_t>(_rigidBodies.size());
    return Error_None;
  } else {
    return Error_InvalidParameter;
  }

}

void CMCPAvatar::operator()(std::shared_ptr<bvh::PackageBase> bvh_) {
  assert(nullptr != bvh_);
  auto postureCache = (*_postureCacheBuilder)(bvh_);
  for (auto join_ : _vJoints) {
    join_->update(postureCache);
  }

  _bvhFrame = bvh_;
    #if 0
  for ( auto join_ : _vJoints ) {
    join_->update(_bvhFrame);
  }
  #endif
  if ( bvh_->version() >=bvh::kV2_0_0_0 ) {
    if (bvh_->version()._version._major ==3) {
      // Brian.Wang todo [25/04/2025] 
      //assert(false);
    } else {
      auto bvhV2 = std::static_pointer_cast<bvh::Package_V2>(bvh_);
      auto& rigidBodyDatas = bvhV2->getRigidBodyDatas();
      for (std::size_t i = 0; i < rigidBodyDatas._size; ++i) {
        updateRigidBody(i, bvhV2);
      }
      if (bvhV2->hasGroundingInfo()) {
        updateGroundablePointsData(bvhV2);
        updateGroundingBones(bvhV2);
      }
    }
  }
}

void CMCPAvatar::operator()(std::shared_ptr<const calc::Package> calc_) {
  _calcFrame = calc_;
  std::size_t index = 0;
  for ( auto data_ : *calc_ ) {
    _vJoints[index]->update(data_, calc_);
    ++index;
  }
}

void CMCPAvatar::operator()(std::shared_ptr<tracker::TrackerBase> tracker_) {
  return;
}

void CMCPAvatar::operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_) {
  return;
}

void CMCPAvatar::updateRigidBody(std::size_t index,
  std::shared_ptr<const bvh::Package_V2> package_) {
  auto id_ = package_->getRigidBodyDatas()._data[index]._id;
  auto iter = _rigidBodies.find(id_);
  std::shared_ptr<CMCPRigidBody> rigidBody;
  if ( iter != _rigidBodies.end() ) {
    rigidBody = iter->second;
  } else {
    rigidBody = std::make_shared<CMCPRigidBody>(id_);
    rigidBody->setCoordinateSystem(_coordinateSystem);
    _rigidBodies.emplace(id_, rigidBody);
  }
  rigidBody->update(index, package_);
}

EMCPError CMCPAvatar::getPostureIndex(uint32_t * postureIndex) {
  if ( nullptr != _bvhFrame ) {
    if ( _bvhFrame->version() >= bvh::kV2_0_0_0 ) {
      auto bvhFrame = std::static_pointer_cast<bvh::Package_V2>(_bvhFrame);
      *postureIndex = bvhFrame->package().FrameIndex;
      return Error_None;
    } else if ( _bvhFrame->version() >= bvh::kV1_1_0_0 ) {
      using Package_V_1_1_0_0 = bvh::PackageT<bvh::BVH_PIPE_DATA_FRAME_EX>;
      auto bvhFrame = std::static_pointer_cast<Package_V_1_1_0_0>(_bvhFrame);
      *postureIndex = bvhFrame->package().FrameIndex;
      return Error_None;
    } else {
      return Error_NotSupported;
    }
  } else if ( nullptr != _calcFrame ) {
    *postureIndex = _calcFrame->frameIndex();
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}


EMCPError CMCPAvatar::getAvatarPostureTime(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond) { 
  if ( nullptr != _bvhFrame ) { 
    if ( _bvhFrame->version() < bvh::kV2_0_0_0 ) { 
      return Error_NoneMessage;
    }
    auto bvhFrame = std::static_pointer_cast<bvh::Package_V2>(_bvhFrame);
    if ( bvhFrame->dataHeader().DataVersion>= kV2_1_0_3 ) { 
      if ( bvhFrame->dataHeader().TimecodeSubframe & 0x80000000 ) { 
        return decode_time_code(hour, minute, second, 
          millisecond, bvhFrame->dataHeader().Timecode);
      }
      else { 
        return Error_NoneMessage;
      }
    }
    else { 
      return Error_NoneMessage;
    }
  } else if ( nullptr != _calcFrame ) { 
    if ( _calcFrame->dataVersion()>= kV2_0_1_0 ) { 
      return _calcFrame->getPostureTime(hour, minute, second, millisecond);
    } else if( _calcFrame->dataVersion() >= kV2_0_0_1 ){
      return _calcFrame->getPostureTimeCompat(hour, minute, second, millisecond);;
    } else { 
      return Error_NoneMessage;
    }
  } else { 
    return Error_NoneMessage;
  }
}
EMCPError CMCPAvatar::getAvatarPosturePtpTime(uint32_t* seconds,
                                              uint32_t* nanoseconds) {
  if (nullptr == _bvhFrame) {
    return Error_NoneMessage;
  }
  if (_bvhFrame->version()._version._major < 3) {
    return Error_NoneMessage;
  }
  auto & v3 = reinterpret_cast<const bvh::Package_V3&>(*_bvhFrame.get());
  if (!v3.package().WithTimecode) {
    return Error_NoneMessage;
  }
  if (v3.package().TimecodeType != 2) {
    return Error_NoneMessage;
  }
  if (seconds == nullptr || nanoseconds == nullptr) {
    return Error_InvalidParameter;
  }
  *seconds = reinterpret_cast<const uint32_t*>(&v3.package().Timecode)[0];
  *nanoseconds= reinterpret_cast<const uint32_t*>(&v3.package().Timecode)[1];
  return Error_None;
}
EMCPError CMCPAvatar::getPostureTimeCode(uint32_t* hour, uint32_t* minute,
                                         uint32_t* second, uint32_t* frame,
                                         uint32_t* rate) {
  if ( nullptr != _bvhFrame ) {
    if ( _bvhFrame->version()>=bvh::kV2_0_0_0 ) {
      if (_bvhFrame->version()._version._major ==3){
        // Brian.Wang todo [25/04/2025] 
        assert(false);
        return Error_NoneMessage;
      } else if (_bvhFrame->version()._version._major <3){
        auto bvhFrame = std::static_pointer_cast<bvh::Package_V2>(_bvhFrame);
        return decode_time_code(hour, minute, second, frame, rate,
                                bvhFrame->package().Timecode);
      }else{
        return Error_NotSupported;
      }
    } else if ( _bvhFrame->version() >= bvh::kV1_1_0_0 ) {
      using Package_V_1_1_0_1 = bvh::PackageT<bvh::BVH_PIPE_DATA_FRAME_EX>;
      auto bvhFrame = std::static_pointer_cast<Package_V_1_1_0_1>(_bvhFrame);
      return decode_time_code(hour, minute, second, frame, rate, bvhFrame->package().Timecode);
    } else {
      return Error_NotSupported;
    }
  } else if ( nullptr != _calcFrame) { 
    if ( _calcFrame->dataVersion()>= kV2_0_1_0 ) { 
      return _calcFrame->getPostureTimeCode(hour, minute, second, frame, rate);
    } else if ( _calcFrame->dataVersion() >= kV2_0_0_1 ) {
      return _calcFrame->getPostureTimeCodeCompat(hour, minute, second, frame, rate);;
    } else {
      return Error_NoneMessage;
    }
  } else {
    return Error_NoneMessage;
  }
}

void CMCPAvatar::init() {
  _vJoints.reserve(JointTag_JointsCount);
  _postureCacheBuilder = std::make_shared<PostureCache::Builder>();
  uint32_t index_ = 0;
  createJointsRecursively(JointTag_Hips, index_, JointTag_Invalid);
}

CMCPAvatar::JointPtr CMCPAvatar::createJointsRecursively(EMCPJointTag joint, uint32_t & jointIndex_, EMCPJointTag jointParent) {
  assert(_vJoints.size() == jointIndex_);

  std::shared_ptr<CMCPJoint> jointPtr = std::make_shared<CMCPJoint>(joint);
  jointPtr->setJointOffset(jointIndex_);
  jointPtr->setSettings(_settings);
  _vJoints.push_back(jointPtr);
  _postureCacheBuilder->addJoint(joint, jointIndex_, jointParent);

  if ( nullptr == _settings
    || ((_settings->bvhSettings()._bvhData & BvhDataType_Mask_LegacyHumanHierarchy) == 0) ) {
    auto iter = bvh::kHierarchy.find(joint);
    if ( iter != bvh::kHierarchy.end() ) {
      jointParent = joint;
      for ( auto childJoint : iter->second ) {
        ++jointIndex_;
        jointPtr->addChild(createJointsRecursively(childJoint, jointIndex_, jointParent));
      }
    }
  } else {
    auto iter = bvh::kLegacyHierarchy.find(joint);
    if ( iter != bvh::kLegacyHierarchy.end() ) {
      jointParent = joint;
      for ( auto childJoint : iter->second ) {
        ++jointIndex_;
        jointPtr->addChild(createJointsRecursively(childJoint, jointIndex_, jointParent));
      }
    }
  }
  return jointPtr;
}

void CMCPAvatar::updateGroundingBones(std::shared_ptr<const bvh::Package_V2> package_) {
  for ( auto joint : _vJoints ) {
    joint->setGrounding(false);
  }
  for ( auto bone_ : package_->groundingBones() ) {
    auto boneTag = CMCPJoint::fromStudio(bone_);
    auto iter = std::find_if(_vJoints.begin(), _vJoints.end(),
      [boneTag] (const JointPtr & joint) {
      return joint->_joint == boneTag;
    });
    if ( iter != _vJoints.end() ) {
      (**iter).setGrounding(true);
    }
  }
}

void CMCPAvatar::updateGroundablePointsData(std::shared_ptr<const bvh::Package_V2> package_) {
  for ( auto joint : _vJoints ) {
    joint->setContactPointData(-1, nullptr);
  }
  auto contactPointDatas_ = package_->groundablePoints();
  for ( int i = 0; i < contactPointDatas_.size(); ++i ) {
    auto boneTag = CMCPJoint::fromStudio(contactPointDatas_[i].bone_id);
    auto iter = std::find_if(_vJoints.begin(), _vJoints.end(),
      [boneTag] (const JointPtr & joint) {
      return joint->_joint == boneTag;
    });
    if ( iter != _vJoints.end() ) {
      (**iter).setContactPointData(i, package_);
    }
  }
}

CMCPAvatar::Manager * CMCPAvatar::Manager::get() {
  static Manager sManager;
  return &sManager;
}

CMCPAvatar::Manager::Manager() { }

CMCPAvatar::Manager::~Manager() { }

EMCPError CMCPAvatar::Manager::GetAvatarIndex(uint32_t * index,
  MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle,
    [&] (auto obj) {
    return obj->getIndex(index);
  });
}

EMCPError CMCPAvatar::Manager::GetAvatarRootJoint(MCPJointHandle_t * pJointHandle,
  MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle,
    [&] (auto obj) {
    return obj->getRootJoint(pJointHandle);
  });
}

EMCPError CMCPAvatar::Manager::GetAvatarJoints(MCPJointHandle_t * pJointHandle, uint32_t * punJointHandle,
  MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle,
    [&] (auto obj) {
    return obj->getJoints(pJointHandle, punJointHandle);
  });
}

EMCPError CMCPAvatar::Manager::GetAvatarJointByName(const char * name, MCPJointHandle_t * pJointHandle,
  MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle,
    [&] (auto obj) {
    return obj->getJointByName(name, pJointHandle);
  });
}

EMCPError CMCPAvatar::Manager::GetAvatarName(const char ** ppstrName, MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle,
    [&] (auto obj) {
    return obj->getName(ppstrName);
  });
}

EMCPError CMCPAvatar::Manager::GetAvatarRigidBodies(MCPRigidBodyHandle_t * pRigidBodies, uint32_t * punRigidBodies,
  MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle,
    [&] (auto obj) {
    return obj->getRigidBodies(pRigidBodies, punRigidBodies);
  });
}

template<typename Stream>
Stream & insert_blank(Stream & stream, int blank) {
  std::string s;
  s.resize(blank, ' ');
  stream << s;
  return stream;
}

template<typename Stream>
Stream & output_children(Stream & stream, EMCPJointTag joint, int level) {
  ++level;
  int blanks = level * 4;
  auto iter = bvh::kHierarchy.find(joint);
  if ( iter != bvh::kHierarchy.end() ) {
    for ( const auto & child : iter->second ) {
      insert_blank(stream, blanks) << "JOINT " << bvh::kJoints[child] << std::endl;
      insert_blank(stream, blanks) << "{" << std::endl;
      output_children(stream, child, level);
      insert_blank(stream, blanks) << "}" << std::endl;
    }
  } else {
    insert_blank(stream, blanks) << "End Site" << std::endl;
  }
  return stream;
}

std::string AvatarJointHierarchy() {
  std::ostringstream out;
  out << "HIERARCHY" << std::endl;
  int level = 0;
  out << "ROOT " << bvh::kJoints[JointTag_Hips] << std::endl;
  out << "{" << std::endl;
  output_children(out, JointTag_Hips, level);
  out << "}" << std::endl;
  return out.str();
}

EMCPError CMCPAvatar::Manager::GetAvatarJointHierarchy(const char ** ppstr) {
  static const std::string kHierarchyString = AvatarJointHierarchy();
  *ppstr = kHierarchyString.c_str();
  return Error_None;
}

EMCPError CMCPAvatar::Manager::GetAvatarPostureIndex(uint32_t * postureIndex, MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle, [postureIndex] (auto object) {
    return object->getPostureIndex(postureIndex);
  });
}

EMCPError CMCPAvatar::Manager::GetAvatarPostureTimeCode(
  uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate,
  MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle,
    [hour, minute, second, frame, rate] (auto object) {
    return object->getPostureTimeCode(hour, minute, second, frame, rate);
  });
}

EMCPError CMCPAvatar::Manager::GetAvatarPostureTime(
  uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond,
  MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle, 
    [hour,minute,second, millisecond] (auto object) {
    return object->getAvatarPostureTime(hour, minute, second, millisecond);
  });
}
EMCPError CMCPAvatar::Manager::GetAvatarPosturePtpTime(
    uint32_t* seconds, uint32_t* nanoseconds, MCPAvatarHandle_t ulAvatarHandle) {
  return run(ulAvatarHandle, [seconds, nanoseconds](auto object) {
    return object->getAvatarPosturePtpTime(seconds, nanoseconds);
  });
}
}