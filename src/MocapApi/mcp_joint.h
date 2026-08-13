#pragma once
#include <list>
#include <memory>

#include "MocapApi.h"
#include "bvh.h"
#include "bvh_application.h"
#include "bvh_euler_2_quat.h"
#include "coordinate_system.h"
#include "mcp_body_part.h"
#include "mcp_sensor_module.h"
#include "mcp_settings.h"

namespace MocapApi {
class PostureCache;
class CMCPJoint : public std::enable_shared_from_this<CMCPJoint> {
 public:
  CMCPJoint(EMCPJointTag joint);

  ~CMCPJoint();

  using WeakPtr = std::weak_ptr<CMCPJoint>;

  using SharedPtr = std::shared_ptr<CMCPJoint>;

  MCPJointHandle_t handle();

  void addChild(std::shared_ptr<CMCPJoint> childJoint);

  void setJointOffset(std::size_t offset_);

  void setSettings(std::shared_ptr<const CMCPSettings> settings);

  void update(std::shared_ptr<bvh::PackageBase> bvhFrame);
  void update(std::shared_ptr<PostureCache> postureCache);

  void update(calc::Package::iterator iter,
              std::shared_ptr<const calc::Package> calc_);

  EMCPError getName(const char** ppstrName);

  EMCPError getChildren(MCPJointHandle_t* pJointHandle,
                        uint32_t* punJointHandle);

  EMCPError getLocalTransformation(float* x, float* y, float* z);

  EMCPError getLocalRotation(float* x, float* y, float* z, float* w);

  EMCPError getLocalRotationByEuler(float* x, float* y, float* z);

  void setBvhEuler2Quat(std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat);

  void setCoordinateSystem(std::shared_ptr<CoordinateSystem> coordinateSystem);

  EMCPError getBodyPart(MCPBodyPartHandle_t* pBodyPartHandle);

  EMCPError getSensorModule(MCPSensorModuleHandle_t* pSensorModuleHandle);

  EMCPError getGroundingState(EMCPGroundingState* pGroundingState);

  EMCPError getGroundablePoints(float* pointsPostion, /*0xyz/1xyz */
                                uint32_t* numberOfBuffer,
                                uint32_t* plowest_index);

  EMCPError getGlobalRotation(float* x, float* y, float* z, float* w);

  EMCPError getGlobalPosition(float* x, float* y, float* z);

  void setGrounding(bool grounding);

  void setContactPointData(int index,
                           std::shared_ptr<const bvh::Package_V2> bvhFrame);

  static EMCPJointTag fromStudio(int);

  class Manager : public IMCPJoint,
                  public base::handle_manager<CMCPJoint, MCPJointHandle_t> {
   public:
    static Manager* get();

    EMCPError GetJointName(const char**, MCPJointHandle_t ulJointHandle);

    EMCPError GetJointLocalRotationByEuler(float* x, float* y, float* z,
                                           MCPJointHandle_t ulJointHandle);

    EMCPError GetJointLocalRotation(float* x, float* y, float* z, float* w,
                                    MCPJointHandle_t ulJointHandle);

    EMCPError GetJointLocalPosition(float* x, float* y, float* z,
                                    MCPJointHandle_t ulJointHandle);

    EMCPError GetJointDefaultLocalPosition(float* x, float* y, float* z,
                                           MCPJointHandle_t ulJointHandle);

    EMCPError GetJointChild(MCPJointHandle_t* pJointHandle,
                            uint32_t* punJointHandle,
                            MCPJointHandle_t ulJointHandle);

    EMCPError GetJointBodyPart(MCPBodyPartHandle_t* pBodyPartHandle,
                               MCPJointHandle_t ulJointHandle);

    EMCPError GetJointSensorModule(MCPSensorModuleHandle_t* pSensorModuleHandle,
                                   MCPJointHandle_t ulJointHandle);

    EMCPError GetJointTag(EMCPJointTag* pJointTag,
                          MCPJointHandle_t ulJointHandle);

    EMCPError GetJointNameByTag(const char**, EMCPJointTag jointTag);

    EMCPError GetJointChildJointTag(EMCPJointTag* pJointTag, uint32_t* pCount,
                                    EMCPJointTag jointTag);

    EMCPError GetJointParentJointTag(EMCPJointTag* pJointTag,
                                     EMCPJointTag jointTag);

    EMCPError GetJointGroundingState(EMCPGroundingState* pGroundingState,
                                     MCPJointHandle_t ulJointHandle);

    EMCPError GetJointGroundablePoints(float* pointsPostion, /*0xyz/1xyz */
                                       uint32_t* numberOfPoints,
                                       uint32_t* plowest_index,
                                       MCPJointHandle_t ulJointHandle);

    EMCPError GetJointGlobalRotation(float* x, float* y, float* z, float* w,
                                     MCPJointHandle_t ulJointHandle);

    EMCPError GetJointGlobalPosition(float* x, float* y, float* z,
                                     MCPJointHandle_t ulJointHandle);

   private:
   private:
    friend class CMCPJoint;

    Manager();

    ~Manager();
  };

  const EMCPJointTag _joint;

 private:
  std::list<SharedPtr> _children;
  MCPJointHandle_t _handle = 0;
  std::shared_ptr<const CMCPSettings> _settings;
  std::size_t _jointOffset;
  std::shared_ptr<bvh::PackageBase> _bvhFrame;

  std::shared_ptr<BvhEuler2Quat> _eulerToQuat;
  std::shared_ptr<CoordinateSystem> _coordinateSystem;

  std::shared_ptr<CMCPSensorModule> _sensorModule;
  std::shared_ptr<CMCPBodyPart> _bodyPart;

  std::unique_ptr<int> _contactPointDataIndex;
  std::unique_ptr<bool> _grounding;
  std::shared_ptr<PostureCache> _postureCache;

 private:
  CMCPJoint(const CMCPJoint& other) = delete;

  CMCPJoint& operator=(const CMCPJoint& other) = delete;

  CMCPJoint(CMCPJoint&& other) = delete;

  CMCPJoint& operator=(CMCPJoint&& other) = delete;
};

}  // namespace MocapApi