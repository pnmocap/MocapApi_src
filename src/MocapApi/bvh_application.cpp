#include "bvh_application.h"
#include <cassert>
#include <algorithm>
namespace MocapApi {

namespace bvh {
const DataVersion kV1_1_0_0(1, 1, 0, 0);
const DataVersion kV2_0_0_0(2, 0, 0, 0);
const DataVersion kV2_1_0_3(2, 1, 0, 3);
const DataVersion kV2_1_0_4(2, 1, 0, 4);

namespace { 
template<class Ty>
bool hasGroundingInfo_(const Ty & bvh_) { 
  if( bvh_.DataVersion >= kV2_1_0_4) {
    return (bvh_.TimecodeSubframe & 0x40000000) == 0x40000000;
  } else {
    return false;
  }
}
}
PackageBase::PackageBase()
  : _size(0) { }

PackageBase::~PackageBase() {
  if (nullptr != _data) {
    operator delete(_data);
  }
}

Package_V2::Package_V2()
  : Super() { }

Package_V2::~Package_V2() { }

bool Package_V2::calcSize(const void * data, std::size_t size) { 
  if ( size < sizeof(BVH_PIPE_DATA_FRAME_EX) ) { 
    return false;
  }
  const BVH_PIPE_DATA_FRAME_EX & bvh_ = *reinterpret_cast<const BVH_PIPE_DATA_FRAME_EX *>(data);
  auto base_size = Super::calcSize(bvh_);
  if ( base_size + sizeof(RigidBodyDatas) > size ) {
    return false;
  }
  const RigidBodyDatas & rigidBodyDatas = *reinterpret_cast<const RigidBodyDatas *>(
    reinterpret_cast<const uint8_t *>(data) + base_size);
  Super::_size = rigidBodyDatas._size * sizeof(RigidBodyData) + sizeof(RigidBodyDatas) + base_size;
  if ( size < Super::_size ) {
    return false;
  } 
  if ( !hasGroundingInfo_(bvh_) ) { 
    return true;
  }
  if ( size <= Super::_size + sizeof(uint32_t) ) {
    return false;
  }
  auto pb = reinterpret_cast<const uint32_t *>(reinterpret_cast<const char *>(data) + Super::_size);
  auto numberOfContactPointData = *pb;
  Super::_size += sizeof(uint32_t);
  if ( numberOfContactPointData * sizeof(ContactPointData) + Super::_size >= size ) {
    return false;
  }
  Super::_size += (numberOfContactPointData * sizeof(ContactPointData));
  pb += 1;
  if ( size < Super::_size + sizeof(uint32_t) ) {
    return false;
  }
  pb = reinterpret_cast<const uint32_t *>(reinterpret_cast<const char *>(data) + Super::_size);
  auto numberOfGroundingBones = *pb;
  Super::_size += sizeof(uint32_t);
  Super::_size += (sizeof(uint32_t) * numberOfGroundingBones);
  return Super::_size <= size;
}
bool Package_V2::init(const void * data, std::size_t size) {
  if ( !calcSize(data, size) ) { 
    return false;
  }
  Super::copyFrame(
    *reinterpret_cast<const BVH_PIPE_DATA_FRAME_EX *>(data));
  return true;
}

const RigidBodyDatas & Package_V2::getRigidBodyDatas() const {
  auto base_size = Super::calcSize(Super::package());
  return *reinterpret_cast<const RigidBodyDatas *>(reinterpret_cast<const uint8_t *>(&Super::package()) + base_size);
}

const BVH_PIPE_DATA_FRAME_EX & Package_V2::dataHeader() const { 
  return Super::package();
}

bool Package_V2::hasGroundingInfo() const {
  return hasGroundingInfo_(package());
}

Package_V2::ContactPointDatas Package_V2::groundablePoints()const {
  auto base_size = Super::calcSize(Super::package());
  auto rigidBodyDatas_ = reinterpret_cast<const RigidBodyDatas *>(reinterpret_cast<const uint8_t *>(&Super::package()) + base_size);
  base_size += (rigidBodyDatas_->_size * sizeof(RigidBodyData) + sizeof(RigidBodyDatas));
  auto pbContactPointDatas = reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(&Super::package()) + base_size);
  return ContactPointDatas(reinterpret_cast<const ContactPointData *>(pbContactPointDatas + 1),
    *pbContactPointDatas);
}

Package_V2::Bones Package_V2::groundingBones()const {
  auto base_size = Super::calcSize(Super::package());
  auto rigidBodyDatas_ = reinterpret_cast<const RigidBodyDatas *>(reinterpret_cast<const uint8_t *>(&Super::package()) + base_size);
  base_size += (rigidBodyDatas_->_size * sizeof(RigidBodyData) + sizeof(RigidBodyDatas));
  auto pbContactPointDatas = reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(&Super::package()) + base_size);
  base_size += (*pbContactPointDatas) * sizeof(ContactPointData) + sizeof(uint32_t);
  auto pbData = reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(&Super::package()) + base_size);
  return Bones(pbData + 1, *pbData);
}

Package_V3::Package_V3() :Super(){}

Package_V3::~Package_V3(){}
bool Package_V3::init(const void *data, std::size_t size) {
  if (!calcSize(data, size)) {
    return false;
  }
  Super::copyFrame(*reinterpret_cast<const BVH_PIPE_DATA_FRAME_V_3*>(data));
  return true;
}
bool Package_V3::calcSize(const void *data, std::size_t size) {
  if (size < sizeof(BVH_PIPE_DATA_FRAME_V_3)) {
    return false;
  }
  const BVH_PIPE_DATA_FRAME_V_3 &bvh_ =
      *reinterpret_cast<const BVH_PIPE_DATA_FRAME_V_3 *>(data);
  auto base_size = Super::calcSize(bvh_);
  if (bvh_.ExtraData != 0) {
    return false;
  }
  Super::_size = base_size;
  return Super::_size <= size;
}

PackageParser::PackageParser(PackageArrivedCallback callback)
  : _bytes()
  , _callback(callback) { }

PackageParser::~PackageParser() { }

namespace {
auto create_package(const BVH_PIPE_DATA_FRAME_EX & hdr) {
  std::shared_ptr<PackageBase> frm = nullptr;
  if ( hdr.DataVersion < kV1_1_0_0 ) {
    frm = std::make_shared<PackageT<BVH_PIPE_DATA_FRAME>>();
  } else if ( hdr.DataVersion < kV2_0_0_0 ) {
    frm = std::make_shared<PackageT<BVH_PIPE_DATA_FRAME_EX>>();
  } else {
    frm = std::make_shared<Package_V2>();
  }
  return frm;
}
std::shared_ptr<PackageBase> create_package(const BVH_PIPE_DATA_FRAME_V_3 &hdr){
  return std::make_shared<Package_V3>();
}
}

int PackageParser::parse(const libdu::Buffer & buffer) {
  int sizeHandled = 0;
  if ( buffer.size() > sizeof(BVH_PIPE_DATA_FRAME_EX) ) {
    auto & hdr = static_cast<const BVH_PIPE_DATA_FRAME_EX &>(buffer);
    if ( kBvh1Tag == hdr.BvhHeaderToken1
      && kBvh2Tag == hdr.BvhHeaderToken2 ) {
      if ( hdr.DataVersion._version._major <= 2 ) { 
        std::shared_ptr<PackageBase> frm = create_package(hdr);
        if ( frm->init(buffer.data(buffer.size()), buffer.size()) ) {
          sizeHandled += frm->size();
          _callback(frm);
        }
        else { 
          ++sizeHandled;
        }
      } else if (hdr.DataVersion._version._major == 3) {
        std::shared_ptr<PackageBase> frm = create_package(reinterpret_cast<const BVH_PIPE_DATA_FRAME_V_3&>( hdr));
        if (frm->init(buffer.data(buffer.size()), buffer.size())) {
          sizeHandled += frm->size();
          _callback(frm);
        } else {
          ++sizeHandled;
        }
      }
      else { 
        ++sizeHandled;
      }
    } else {
      ++sizeHandled;
    }
  }
  return sizeHandled;
}

void PackageParser::parseCache() {
  std::size_t index;
  int sss = _bytes.size();
  for ( index = 0; index < _bytes.size(); index ) {
    if ( (_bytes.size() - index) > sizeof(BVH_PIPE_DATA_FRAME_EX) ) {
      auto hdr = reinterpret_cast<BVH_PIPE_DATA_FRAME_EX *>(&_bytes[index]);
      if ( kBvh1Tag == hdr->BvhHeaderToken1
        && kBvh2Tag == hdr->BvhHeaderToken2 ) {
        std::shared_ptr<PackageBase> frm = create_package(*hdr);
        if ( frm->init(&_bytes[index], _bytes.size() - index) ) {
          int sssa = frm->size();
          index += frm->size();
          _callback(frm);
        } else {
          // data is not full [1/29/2021 brian.wang]
          break;
        }
      } else {
        // error data [1/29/2021 brian.wang]
        ++index;
      }
    } else {
      // data is not full [1/29/2021 brian.wang]
      break;
    }
  }
  if ( index > 0 ) {
    _bytes.erase(0, index);
  }
}

}
}