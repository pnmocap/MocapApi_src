#pragma once
#include "MocapApi.h"
#include <memory>
namespace MocapApi {
namespace bvh {
class PackageBase;
}
class BvhEuler2Quat;
class CoordinateSystem;
class PostureCache {
 public:
  PostureCache();
  ~PostureCache();
  class Builder {
   public:
    Builder();

    ~Builder();

    void setBvhEuler2Quat(
        std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat);

    void setCoordinateSystem(std::shared_ptr<CoordinateSystem> coordinateSystem);

    void addJoint(EMCPJointTag joint_, uint32_t jointIndex_,
                  EMCPJointTag jointParent_);

    std::shared_ptr<PostureCache> operator()(
        std::shared_ptr<bvh::PackageBase> package);

    Builder(const Builder & other) = delete;
    Builder& operator= (const Builder & other) = delete;
    Builder(Builder && other) = delete;
    Builder& operator= (Builder && other) = delete;
    class Impl;
    Impl* impl(void) const;

   private:
    std::shared_ptr<Impl> _impl;
  };

  std::shared_ptr<const bvh::PackageBase> package() const;

  EMCPError getLocalRotationByEuler(float* v0, float* v1, float* v2,
                               EMCPJointTag joint_);
  EMCPError getLocalRotation(float* x, float* y, float* z, float* w,
                        EMCPJointTag joint_);
  EMCPError getLocalTransformation(float* x, float* y, float* z,
                              EMCPJointTag joint_);

  EMCPError getGlobalRotation(float* x, float* y, float* z, float* w,
                         EMCPJointTag joint_);

  EMCPError getGlobalPosition(float* x, float* y, float* z, EMCPJointTag joint_);

  PostureCache(const PostureCache & other) = delete;
  PostureCache& operator= (const PostureCache & other) = delete;
  PostureCache(PostureCache && other) = delete;
  PostureCache& operator= (PostureCache && other) = delete;
  class Impl;
  PostureCache(std::unique_ptr<Impl> impl_);
  Impl* impl(void) const;

 private:
  std::unique_ptr<Impl> _impl;
};

}  // namespace MocapApi