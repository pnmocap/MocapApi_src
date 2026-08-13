#pragma once
#include "MocapApi.h"
#include <memory>
#include <list>
#include "bvh_application.h"
#include "mcp_joint.h"
#include "mcp_settings.h"
#include "mcp_rigid_body.h"
#include "calc_package.h"
#include "handle_manager.hpp"
#include "package_cache.h"
#include <unordered_map>
#include "posture_calc.h"

namespace MocapApi {

class CoordinateSystem;

class CMCPAvatar
  : public PackageCache::AbstractHandler {
public:

  explicit CMCPAvatar(std::shared_ptr<const CMCPSettings> settings);

  ~CMCPAvatar();

  EMCPError getJoints(MCPJointHandle_t * pJointHandle, uint32_t * punJointHandle);

  EMCPError getRootJoint(MCPJointHandle_t * pJointHandle);

  EMCPError getJointByName(const char * name, MCPJointHandle_t * pJointHandle);

  EMCPError getIndex(uint32_t * index);

  EMCPError getName(const char **);

  EMCPError getRigidBodies(MCPRigidBodyHandle_t * pRigidBodies, uint32_t * punRigidBodies);

  EMCPError getPostureIndex(uint32_t * postureIndex);

  EMCPError getPostureTimeCode(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate);

  EMCPError getAvatarPostureTime(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond);

  EMCPError getAvatarPosturePtpTime(uint32_t *seconds, uint32_t *nanoseconds);

  void setBvhEuler2Quat(std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat);

  void setCoordinateSystem(std::shared_ptr<CoordinateSystem> coordinateSystem);

  // override from PackageCache::AbstractHandler [5/21/2021 brian.wang]
  void operator()(std::shared_ptr<bvh::PackageBase> bvh_);

  void operator()(std::shared_ptr<const calc::Package> calc_);

  void operator()(std::shared_ptr<tracker::TrackerBase> tracker_);

  void operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_);

  class Manager
    : public IMCPAvatar
    , public base::handle_manager<CMCPAvatar, MCPAvatarHandle_t> {
  public:
    static Manager * get();

    EMCPError GetAvatarIndex(uint32_t * index,
      MCPAvatarHandle_t ulAvatarHandle);

    EMCPError GetAvatarRootJoint(MCPJointHandle_t * pJointHandle,
      MCPAvatarHandle_t ulAvatarHandle);

    EMCPError GetAvatarJoints(MCPJointHandle_t * pJointHandle, uint32_t * punJointHandle,
      MCPAvatarHandle_t ulAvatarHandle);

    EMCPError GetAvatarJointByName(const char * name, MCPJointHandle_t * pJointHandle,
      MCPAvatarHandle_t ulAvatarHandle);

    EMCPError GetAvatarName(const char **,
      MCPAvatarHandle_t ulAvatarHandle);

    EMCPError GetAvatarRigidBodies(MCPRigidBodyHandle_t * pRigidBodies, uint32_t * punRigidBodies,
      MCPAvatarHandle_t ulAvatarHandle);

    EMCPError GetAvatarJointHierarchy(const char **);

    EMCPError GetAvatarPostureIndex(uint32_t * postureIndex, MCPAvatarHandle_t ulAvatarHandle);

    EMCPError GetAvatarPostureTimeCode(
      uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate,
      MCPAvatarHandle_t ulAvatarHandle) override final;

    EMCPError GetAvatarPostureTime(
      uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond,
      MCPAvatarHandle_t ulAvatarHandle) override final;
   EMCPError GetAvatarPosturePtpTime(
       uint32_t *seconds, uint32_t *nanoseconds,
       MCPAvatarHandle_t ulAvatarHandle)override final;

  private:

  private:
    Manager();

    ~Manager();
  };

  using JointPtr = CMCPJoint::SharedPtr;

private:
  friend class base::handle_manager<CMCPAvatar, MCPAvatarHandle_t>;
  MCPAvatarHandle_t _handle = 0;
  std::vector<JointPtr> _vJoints;
  std::shared_ptr<bvh::PackageBase> _bvhFrame;
  std::shared_ptr<const calc::Package> _calcFrame;
  std::shared_ptr<const CMCPSettings> _settings;
  std::unordered_map<int, std::shared_ptr<CMCPRigidBody>> _rigidBodies;
  std::shared_ptr<CoordinateSystem> _coordinateSystem;
  std::shared_ptr<PostureCache::Builder> _postureCacheBuilder;

private:
  void init();

  JointPtr createJointsRecursively(EMCPJointTag joint, uint32_t & index_, EMCPJointTag jointParent);

  void updateRigidBody(std::size_t index,
    std::shared_ptr<const bvh::Package_V2> package_);

  void updateGroundablePointsData(std::shared_ptr<const bvh::Package_V2> package_);

  void updateGroundingBones(std::shared_ptr<const bvh::Package_V2> package_);
};
}
