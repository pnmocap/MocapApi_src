#include "posture_calc.h"
#include <iostream>
#include <ostream>
#include <strstream>
#include <sstream>
#include <Eigen/Eigen>
#include <cassert>
#include <unordered_map>

#include "bvh_application.h"
#include "bvh_euler_2_quat.h"
#include "coordinate_system.h"
namespace MocapApi {
struct JointDecl {
  uint32_t _jointIndex;
  EMCPJointTag _parent;
  std::list<EMCPJointTag> _children;
};
struct JointsMapper {
  std::unordered_map<EMCPJointTag, JointDecl> _jointsMapper;
  std::shared_ptr<BvhEuler2Quat> _bvhEuler2Quat;
  std::shared_ptr<CoordinateSystem> _coordinateSystem;
};
class PostureCache::Impl {
 public:
  Impl(std::shared_ptr<bvh::PackageBase> package,
       std::shared_ptr<const JointsMapper> jointsMapper_)
      : _package(package), _jointsMapper(jointsMapper_) {}
  ~Impl() {}

  EMCPError getLocalRotationByEuler(float* v0, float* v1, float* v2,
                                    EMCPJointTag joint_) {
    assert(nullptr != _package);
    assert(nullptr != _jointsMapper);
    auto iter = _jointsMapper->_jointsMapper.find(joint_);
    if (iter != _jointsMapper->_jointsMapper.end()) {
      std::size_t motion_data_offset = _package->hasTransformation(joint_)
                                           ? (iter->second._jointIndex * 6 + 3)
                                           : (iter->second._jointIndex * 3 + 3);
      *v0 = _package->motionData()[motion_data_offset];
      ++motion_data_offset;
      *v1 = _package->motionData()[motion_data_offset];
      ++motion_data_offset;
      *v2 = _package->motionData()[motion_data_offset];
      return Error_None;
    } else {
      return Error_InvalidParameter;
    }
  }
  EMCPError getLocalRotation(float* x, float* y, float* z, float* w,
                             EMCPJointTag joint_) {
    float v0, v1, v2;
    if (auto err_ = getLocalRotationByEuler(&v0, &v1, &v2, joint_);
        err_ == Error_None) {
      assert(nullptr != _jointsMapper);
      assert(nullptr != _jointsMapper->_bvhEuler2Quat);
      (*_jointsMapper->_bvhEuler2Quat)(v0, v1, v2, x, y, z, w);
      return Error_None;
    } else {
      return err_;
    }
  }
  EMCPError getLocalTransformation(float* x, float* y, float* z,
                                   EMCPJointTag joint_) {
    assert(nullptr != _package);
    assert(nullptr != _jointsMapper);
    if (_package->hasTransformation(joint_)) {
      auto iter = _jointsMapper->_jointsMapper.find(joint_);
      if (iter != _jointsMapper->_jointsMapper.end()) {
        auto motion_data_offset = iter->second._jointIndex * 6;
        *x = _package->motionData()[motion_data_offset++];
        *y = _package->motionData()[motion_data_offset++];
        *z = _package->motionData()[motion_data_offset];
        if ((*_jointsMapper->_coordinateSystem)(*x, *y, *z)) {
          return Error_None;
        } else {
          return Error_NotSupported;
        }
      } else {
        return Error_InvalidParameter;
      }
    } else {
      return Error_WithoutTransformation;
    }
  }

  EMCPError getGlobalRotation(float* x, float* y, float* z, float* w,
                              EMCPJointTag joint_) {
    if (auto iter = _globalMap.find(joint_); iter != _globalMap.end()) {
      *x = iter->second._q.x();
      *y = iter->second._q.y();
      *z = iter->second._q.z();
      *w = iter->second._q.w();
      return Error_None;
    } else {
      return calcGlobalRotation(x, y, z, w, joint_);
    }
  }

  EMCPError getGlobalPosition(float* x, float* y, float* z,
                              EMCPJointTag joint_) {
    if (auto iter = _globalMap.find(joint_); iter != _globalMap.end()) {
      *x = iter->second._v.x();
      *y = iter->second._v.y();
      *z = iter->second._v.z();
      return Error_None;
    } else {
      return calcGlobalPosition(x, y, z, joint_);
    }
  }

  std::shared_ptr<const JointsMapper> _jointsMapper;
  std::shared_ptr<bvh::PackageBase> _package;
  struct GlobalJoint {
    Eigen::Quaternionf _q;
    Eigen::Vector3f _v;
  };
  std::unordered_map<EMCPJointTag, GlobalJoint> _globalMap;
  EMCPError calcGlobalRotation(float* x, float* y, float* z, float* w,
                               EMCPJointTag joint_) {
    if (joint_ == JointTag_Hips) {
       auto err = getLocalRotation(&_globalMap[joint_]._q.x(), &_globalMap[joint_]._q.y(), &_globalMap[joint_]._q.z(), &_globalMap[joint_]._q.w(), joint_);
      if (err == Error_None) {
         err = getLocalTransformation(&_globalMap[joint_]._v.x(),&_globalMap[joint_]._v.y(), &_globalMap[joint_]._v.z(), joint_);
        if (err == Error_None){
           *x = _globalMap[joint_]._q.x();
           *y = _globalMap[joint_]._q.y();
           *z = _globalMap[joint_]._q.z();
           *w = _globalMap[joint_]._q.w();
           return Error_None;
        } else{
          return err;
        }
      } else {
        return err;
      }
    } else {
      if (auto iter = _jointsMapper->_jointsMapper.find(joint_);
          iter != _jointsMapper->_jointsMapper.end()) {
        assert(iter->second._parent != JointTag_Invalid);
        Eigen::Quaternionf qp;
        if (auto err_ = getGlobalRotation(&qp.x(), &qp.y(), &qp.z(), &qp.w(),
                                          iter->second._parent);
            err_ == Error_None) {
          Eigen::Vector3f vp;
          if(err_ = getGlobalPosition(&vp.x(), &vp.y(), &vp.z(),
                                   iter->second._parent);
              err_ == Error_None) {
            Eigen::Quaternionf q;
            getLocalRotation(&q.x(), &q.y(), &q.z(), &q.w(), joint_);
            Eigen::Vector3f v;
            getLocalTransformation(&v.x(), &v.y(), &v.z(), joint_);
            _globalMap[joint_]._q = qp * q;
            _globalMap[joint_]._v = qp * v + vp;
            *x = _globalMap[joint_]._q.x();
            *y = _globalMap[joint_]._q.y();
            *z = _globalMap[joint_]._q.z();
            *w = _globalMap[joint_]._q.w();
          }
          ;
          return Error_None;
        } else {
          return err_;
        }
      } else {
        return Error_InvalidParameter;
      }
    }
  }
  EMCPError calcGlobalPosition(float* x, float* y, float* z,
                               EMCPJointTag joint_) {
    if (joint_ == JointTag_Hips) {
      auto err = getLocalRotation(
          &_globalMap[joint_]._q.x(), &_globalMap[joint_]._q.y(),
          &_globalMap[joint_]._q.z(), &_globalMap[joint_]._q.w(), joint_);
      if (err == Error_None) {
        err = getLocalTransformation(&_globalMap[joint_]._v.x(),
                                     &_globalMap[joint_]._v.y(),
                                     &_globalMap[joint_]._v.z(), joint_);
        if (err == Error_None) {
          *x = _globalMap[joint_]._v.x();
          *y = _globalMap[joint_]._v.y();
          *z = _globalMap[joint_]._v.z();
          return Error_None;
        } else {
          return err;
        }
      } else {
        return err;
      }
    } else {
      if (auto iter = _jointsMapper->_jointsMapper.find(joint_);
          iter != _jointsMapper->_jointsMapper.end()) {
        assert(iter->second._parent != JointTag_Invalid);
        Eigen::Quaternionf qp;
        if (auto err_ = getGlobalRotation(&qp.x(), &qp.y(), &qp.z(), &qp.w(),
                                          iter->second._parent);
            err_ == Error_None) {
          Eigen::Vector3f vp;
          if (err_ = getGlobalPosition(&vp.x(), &vp.y(), &vp.z(),
                                          iter->second._parent);err_ == Error_None){
            Eigen::Quaternionf q;
            getLocalRotation(&q.x(), &q.y(), &q.z(), &q.w(), joint_);
            Eigen::Vector3f v;
            getLocalTransformation(&v.x(), &v.y(), &v.z(), joint_);
            _globalMap[joint_]._q = qp * q;
            _globalMap[joint_]._v = qp * v + vp;
            *x = _globalMap[joint_]._v.x();
            *y = _globalMap[joint_]._v.y();
            *z = _globalMap[joint_]._v.z();
            return Error_None;
          } else {
            return err_;
          }
          
        } else {
          return err_;
        }
      } else {
        return Error_InvalidParameter;
      }
    }
  }
};

class PostureCache::Builder::Impl : public JointsMapper {};

PostureCache::PostureCache() {}
PostureCache::~PostureCache() {}
PostureCache::PostureCache(std::unique_ptr<Impl> impl_)
    : _impl(std::move(impl_)) {}
PostureCache::Impl* PostureCache::impl(void) const { return _impl.get(); }

std::shared_ptr<const bvh::PackageBase> PostureCache::package() const {
  assert(nullptr != _impl);
  return _impl->_package;
}
EMCPError PostureCache::getLocalRotationByEuler(float* v0, float* v1, float* v2,
                                                EMCPJointTag joint_) {
  assert(nullptr != _impl);
  return _impl->getLocalRotationByEuler(v0, v1, v2, joint_);
}
EMCPError PostureCache::getLocalRotation(float* x, float* y, float* z, float* w,
                                         EMCPJointTag joint_) {
  assert(nullptr != _impl);
  return _impl->getLocalRotation(x, y, z, w, joint_);
}
EMCPError PostureCache::getLocalTransformation(float* x, float* y, float* z,
                                               EMCPJointTag joint_) {
  assert(nullptr != _impl);
  return _impl->getLocalTransformation(x, y, z, joint_);
}
EMCPError PostureCache::getGlobalRotation(float* x, float* y, float* z,
                                          float* w, EMCPJointTag joint_) {
  assert(nullptr != _impl);
  return _impl->getGlobalRotation(x, y, z, w, joint_);
}

EMCPError PostureCache::getGlobalPosition(float* x, float* y, float* z,
                                          EMCPJointTag joint_) {
  assert(nullptr != _impl);
  return _impl->getGlobalPosition(x, y, z, joint_);
}

PostureCache::Builder::Builder() : _impl(std::make_shared<Impl>()) {}

PostureCache::Builder::~Builder() {}

void PostureCache::Builder::setBvhEuler2Quat(
    std::shared_ptr<BvhEuler2Quat> bvhEuler2Quat) {
  assert(nullptr != _impl);
  _impl->_bvhEuler2Quat = bvhEuler2Quat;
}
void PostureCache::Builder::setCoordinateSystem(
    std::shared_ptr<CoordinateSystem> coordinateSystem) {
  assert(nullptr != _impl);
  _impl->_coordinateSystem = coordinateSystem;
}

void PostureCache::Builder::addJoint(EMCPJointTag joint_, uint32_t jointIndex_,
                                     EMCPJointTag jointParent_) {
  assert(nullptr != _impl);
  assert(_impl.use_count() == 1);
  _impl->_jointsMapper[joint_]._parent = jointParent_;
  _impl->_jointsMapper[joint_]._jointIndex = jointIndex_;
  _impl->_jointsMapper[jointParent_]._children.push_back(joint_);
}
std::shared_ptr<PostureCache> PostureCache::Builder::operator()(
    std::shared_ptr<bvh::PackageBase> package) {
  assert(nullptr != _impl);
  assert(nullptr != package);

  return std::make_shared<PostureCache>(
      std::make_unique<PostureCache::Impl>(package, _impl));
}
PostureCache::Builder::Impl* PostureCache::Builder::impl(void) const {
  return _impl.get();
}

}  // namespace MocapApi