#include "calc_package.h"
#include <cassert>
#include <cstring>
#include "timecode_dec.h"

namespace MocapApi {
namespace calc {

namespace {
const DataVersion kV2_0_1_0(2, 0, 1, 0);
const DataVersion kV2_0_0_0(2, 0, 0, 0);
const DataVersion kV2_0_0_1(2, 0, 0, 1);

}
using namespace calc;

Package::Package(const FrameHeader & header_)
  : _header(nullptr)
  , _blockSize()
  , bone_index(nullptr)
  , sensor_quat(nullptr)
  , sensor_gyro(nullptr)
  , sensor_acc(nullptr)
  , joint_velo(nullptr)
  , joint_posi(nullptr)
  , bone_q(nullptr)
  , lost(nullptr) {
  _blockSize = calcBlockSize(header_);
  assert(_blockSize > 0);
}
#define _D() (reinterpret_cast<const FrameHeader*>(&header_))

size_t Package::calcBlockSize(const FrameHeader & header_) {
  size_t size_ = 0;
  switch ( _D()->category ) {
  case kCategory_PnsNue:
    size_ = calcBlockSizeForPNS(header_);
    break;
  case kCategory_PnlNed:
    size_ = calcBlockSizeForPNL(header_);
    break;
  default:
    break;
  }
  assert((header_.version < kV2_0_1_0) ||
    (reinterpret_cast<const FrameHeaderV2_0_1_0 &>(header_).size_of_block == size_));
  return size_;
}

size_t Package::calcBlockSizeForPNS(const FrameHeader & header_) {
  size_t offset = 0;
  if ( reinterpret_cast<const PnsNueDataMaskV2_0_1_0 *>(&_D()->data_mask)->bone_index != 0 ) {
    bone_index = std::make_unique<size_t>(offset);
    offset += sizeof(int32_t);
  }
  if ( reinterpret_cast<const PnsNueDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_quat != 0 ) {
    sensor_quat = std::make_unique<size_t>(offset);
    offset += sizeof(Quaternionf);
  }
  if ( reinterpret_cast<const PnsNueDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_gyro != 0 ) {
    sensor_gyro = std::make_unique<size_t>(offset);
    offset += sizeof(Vector3f);
  }
  if ( reinterpret_cast<const PnsNueDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_acc != 0 ) {

    sensor_acc = std::make_unique<size_t>(offset);
    offset += sizeof(Vector3f);
  }
  if ( reinterpret_cast<const PnsNueDataMaskV2_0_1_0 *>(&_D()->data_mask)->joint_velo != 0 ) {
    joint_velo = std::make_unique<size_t>(offset);
    offset += sizeof(Vector3f);
  }
  if ( reinterpret_cast<const PnsNueDataMaskV2_0_1_0 *>(&_D()->data_mask)->joint_posi != 0 ) {

    joint_posi = std::make_unique<size_t>(offset);
    offset += sizeof(Vector3f);
  }
  if ( reinterpret_cast<const PnsNueDataMaskV2_0_1_0 *>(&_D()->data_mask)->bone_q != 0 ) {

    bone_q = std::make_unique<size_t>(offset);
    offset += sizeof(Quaternionf);
  }
  if ( reinterpret_cast<const PnsNueDataMaskV2_0_1_0 *>(&_D()->data_mask)->lost != 0 ) {
    lost = std::make_unique<size_t>(offset);
    offset += sizeof(int32_t);
  }
  return offset;
}

size_t Package::calcBlockSizeForPNL(const FrameHeader & header_) {
  size_t offset = 0;
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->group != 0 ) {
    offset += sizeof(int32_t);
  }
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_id != 0 ) {
    sensorId = std::make_unique<size_t>(offset);
    offset += sizeof(int32_t);
  }
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->lost != 0 ) {
    offset += sizeof(int32_t);
  }
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_quat != 0 ) {
    sensor_quat = std::make_unique<size_t>(offset);
    offset += sizeof(Quaternionf);
  }
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_gyro != 0 ) {
    sensor_gyro = std::make_unique<size_t>(offset);
    offset += sizeof(Vector3f);
  }
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_acc != 0 ) {
    sensor_acc = std::make_unique<size_t>(offset);
    offset += sizeof(Vector3f);
  }
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_mag != 0 ) {
    sensor_mag = std::make_unique<size_t>(offset);
    offset += sizeof(Vector3f);
  }
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sensor_temp != 0 ) {
    sensor_temp = std::make_unique<size_t>(offset);
    offset += sizeof(float);
  }
  if ( reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sys_tc != 0 || 
    reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->uni_tc != 0 ) { 
    timestamp = std::make_unique<size_t>(offset);
    offset += sizeof(uint32_t);
  }
  return offset;
}
#undef _D

bool Package::init(const void * pbData, size_t cbData) {
  auto  header_ = reinterpret_cast<const FrameHeader *>(pbData);
  if ( cbData >= header_->data_size + sizeof(FrameHeader) ) {
    _header = reinterpret_cast<FrameHeader *>(operator new(header_->data_size + sizeof(FrameHeader)));
    ::memcpy(_header, header_,
      header_->data_size + sizeof(FrameHeader));
    return true;
  } else {
    // not full [7/15/2022 brian.wang]
    return false;
  }
}

Package::~Package() {
  if ( nullptr != _header ) {
    operator delete(_header);
  }
}

#define _D() (reinterpret_cast<const FrameHeader*>(_header))

bool Package::test_pnl(TestFlag flag) const {
  bool tr = false;
  switch ( flag ) {
  case kPNLabGroupToken:
    tr = (reinterpret_cast<const PnlNedDataMask *>(&_D()->data_mask)->group != 0);
    break;
  case kPNLabSensorId:
    tr = (reinterpret_cast<const PnlNedDataMask *>(&_D()->data_mask)->sensor_id != 0);
    break;
  case kPNLabLostFlag:
    tr = (reinterpret_cast<const PnlNedDataMask *>(&_D()->data_mask)->lost != 0);
    break;
  case kPNLabSensorQuaternion:
    tr = (reinterpret_cast<const PnlNedDataMask *>(&_D()->data_mask)->sensor_quat != 0);
    break;
  case kPNLabSensorAngularVelocity:
    tr = (reinterpret_cast<const PnlNedDataMask *>(&_D()->data_mask)->sensor_gyro != 0);
    break;
  case kPNLabSensorAcceleratedVelocity:
    tr = (reinterpret_cast<const PnlNedDataMask *>(&_D()->data_mask)->sensor_acc != 0);
    break;
  case kPNLabSensorMagnetism:
    tr = (reinterpret_cast<const PnlNedDataMask *>(&_D()->data_mask)->sensor_mag != 0);
    break;
  case kPNLabSensorTemperature:
    tr = (reinterpret_cast<const PnlNedDataMask *>(&_D()->data_mask)->sensor_temp != 0);
    break;
  case kSysTimecode:
    if ( _D()->version >= kV2_0_1_0 ) {
      tr = (reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sys_tc != 0);
    } else {
      tr = false;
    }
    break;
  case kUniTimecode:
    if ( _D()->version >= kV2_0_1_0 ) {
      tr = (reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->uni_tc != 0);
    } else {
      tr = false;
    }
    break;
  default:
    assert(false);
    break;
  }
  return tr;
}

bool Package::test_pns(TestFlag flag) const {
  bool tr = false;
  switch ( flag ) {
  case kBodyPartPosition:
    tr = (reinterpret_cast<const PnsNueDataMask *>(&_D()->data_mask)->joint_posi != 0);
    break;
  case kBodyPartDisplacementSpeed:
    tr = (reinterpret_cast<const PnsNueDataMask *>(&_D()->data_mask)->joint_velo != 0);
    break;
  case kBodyPartPosture:
    tr = (reinterpret_cast<const PnsNueDataMask *>(&_D()->data_mask)->bone_q != 0);
    break;
  case kSensorModulePosture:
    tr = (reinterpret_cast<const PnsNueDataMask *>(&_D()->data_mask)->sensor_quat != 0);
    break;
  case kSensorModuleAngularVelocity:
    tr = (reinterpret_cast<const PnsNueDataMask *>(&_D()->data_mask)->sensor_gyro != 0);
    break;
  case kSensorModuleAcceleratedVelocity:
    tr = (reinterpret_cast<const PnsNueDataMask *>(&_D()->data_mask)->sensor_acc != 0);
    break;
  case kSysTimecode:
    if ( _D()->version >= kV2_0_0_1 ) {
      tr = (reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->sys_tc != 0);
    } else {
      tr = false;
    }
    break;
  case kUniTimecode:
    if ( _D()->version >= kV2_0_0_1 ) {
      tr = (reinterpret_cast<const PnlNedDataMaskV2_0_1_0 *>(&_D()->data_mask)->uni_tc != 0);
    } else {
      tr = false;
    }
    break;
  default:
    break;
  }
  return tr;
}

bool Package::fromPNL() const {
  return kCategory_PnlNed == _D()->category;
}

bool Package::fromPNS() const {
  return kCategory_PnsNue == _D()->category;
}

std::size_t Package::count() const {
  return _D()->data_size / _blockSize;
}

bool Package::test(TestFlag flag) const {
  bool tr = false;
  switch ( _D()->category ) {
  case kCategory_PnsNue:
    tr = test_pns(flag);
    break;
  case kCategory_PnlNed:
    tr = test_pnl(flag);
    break;
  default:
    break;
  }
  return tr;
}

uint32_t Package::avatarIndex() const {
  return _D()->chr_index;
}

uint32_t Package::frameIndex() const {
  return _D()->frame_index;
}
const char * Package::avatarName() const {
  return reinterpret_cast<const char *>(_D()->chr_name);
}

#undef  _D

#define _D() (reinterpret_cast<const FrameHeader*>(_package->_header))

Package::iterator::iterator()
  : _data(nullptr)
  , _package(nullptr) { }

Package::iterator::iterator(const iterator & other)
  : _data(other._data)
  , _package(other._package) { }

Package::iterator & Package::iterator::operator = (const iterator & other) {
  _data = other._data;
  _package = other._package;
  return *this;
}

Package::iterator::~iterator() { }

void Package::iterator::getSensorModulePosture(float * x, float * y, float * z, float * w) const {
  assert(_package);
  if ( nullptr != _package->sensor_quat ) {
    const auto & q = *reinterpret_cast<const Quaternionf *>(&_data[*_package->sensor_quat]);
    *x = q.x;
    *y = q.y;
    *z = q.z;
    *w = q.w;
  } else {
    // error [11/23/2020 brian.wang]
    assert(false);
  }
}

void Package::iterator::getSensorModuleAngularVelocity(float * x, float * y, float * z) const {
  if ( nullptr != _package->sensor_gyro ) {
    const auto & v = *reinterpret_cast<const Vector3f *>(&_data[*_package->sensor_gyro]);
    *x = v.x;
    *y = v.y;
    *z = v.z;
  } else {
    // error [11/23/2020 brian.wang]
    assert(false);
  }

}

void Package::iterator::getSensorModuleAcceleratedVelocity(float * x, float * y, float * z) const {
  if ( nullptr != _package->sensor_acc != 0 ) {
    const auto & v = *reinterpret_cast<const Vector3f *>(&_data[*_package->sensor_acc]);
    *x = v.x;
    *y = v.y;
    *z = v.z;
  } else {
    // error [11/23/2020 brian.wang]
    assert(false);
  }
}

void Package::iterator::getBodyPartPosition(float * x, float * y, float * z) {
  if ( nullptr != _package->joint_posi != 0 ) {
    const auto & v = *reinterpret_cast<const Vector3f *>(&_data[*_package->joint_posi]);
    *x = v.x;
    *y = v.y;
    *z = v.z;
  } else {
    // error [11/23/2020 brian.wang]
    assert(false);
  }
}

void Package::iterator::getBodyPartDisplacementSpeed(float * x, float * y, float * z) {
  if ( nullptr != _package->joint_velo != 0 ) {
    const auto & v = *reinterpret_cast<const Vector3f *>(&_data[*_package->joint_velo]);
    *x = v.x;
    *y = v.y;
    *z = v.z;
  } else {
    // error [11/23/2020 brian.wang]
    assert(false);
  }
}

void Package::iterator::getSensorId(uint32_t * id) const {
  assert(nullptr != _package->sensorId);
  *id = *reinterpret_cast<const uint32_t *>(&_data[*_package->sensorId]);
}

void Package::iterator::getSensorMagnetism(float * x, float * y, float * z) {
  if ( nullptr != _package->sensor_mag != 0 ) {
    const auto & v = *reinterpret_cast<const Vector3f *>(&_data[*_package->sensor_mag]);
    *x = v.x;
    *y = v.y;
    *z = v.z;
  } else {
    // error [5/25/2021 brian.wang]
    assert(false);
  }
}

void Package::iterator::getSensorTemperature(float * temperature) {
  if ( nullptr != _package->sensor_temp != 0 ) {
    *temperature = *reinterpret_cast<const float *>(&_data[*_package->sensor_temp]);
  } else {
    // error [5/25/2021 brian.wang]
    assert(false);
  }
}

void Package::iterator::getPostureTime(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond) {
  assert(nullptr != _package);
  assert(nullptr != _package->timestamp);
  decode_time_code(hour, minute, second, millisecond,
    reinterpret_cast<const uint32_t &>(_data[*_package->timestamp]));
}

void Package::iterator::getPostureTimeCode(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate) {
  assert(nullptr != _package);
  assert(nullptr != _package->timestamp);
  decode_time_code(hour, minute, second, frame, rate,
    reinterpret_cast<const uint32_t &>(_data[*_package->timestamp]));
}


void Package::iterator::getBodyPartPosture(float * x, float * y, float * z, float * w) {
  if ( nullptr != _package->bone_q != 0 ) {
    const auto & q = *reinterpret_cast<const Quaternionf *>(&_data[*_package->bone_q]);
    *x = q.x;
    *y = q.y;
    *z = q.z;
    *w = q.w;
  } else {
    // error [11/23/2020 brian.wang]
    assert(false);
  }
}

Package::iterator & Package::iterator::operator++() {
  assert(nullptr != _package);
  assert(nullptr != _data);
  _data += _package->_blockSize;
  return *this;
}

bool Package::iterator::operator!=(const iterator & other) const {
  return (_data != other._data)
    || (_package != other._package);
}


Package::iterator::iterator(const iterator && other)
  : _data(other._data)
  , _package(other._package) { }

Package::iterator & Package::iterator::operator = (const iterator && other) {
  _data = other._data;
  _package = other._package;
  return *this;
}

Package::iterator Package::iterator::operator*() const {
  return Package::iterator(*this);
}

Package::iterator Package::begin() const {
  Package::iterator iter;
  iter._data = &reinterpret_cast<const uint8_t *>(_header + 1)[0];
  iter._package = this;
  return iter;
}

Package::iterator Package::end() const {
  assert(nullptr != _header);
  assert(_blockSize > 0);

  Package::iterator iter;
  iter._data = &reinterpret_cast<const uint8_t *>(_header + 1)[_header->data_size];
  iter._package = this;
  return iter;
}

size_t Package::size() const {

  return _header->data_size + sizeof(FrameHeader);
}
const DataVersion & Package::dataVersion() const {
  return _header->version;
}

EMCPError Package::getPostureTimeCompat(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond) const { 
  assert(_header->category == kCategory_PnsNue);
  if ( test(calc::Package::kSysTimecode) ) { 
    return decode_time_code(hour, minute, second, millisecond,
      reinterpret_cast<const FrameHeaderV2_0_0_1 *>(_header)->timecode);
  }
  else { 
    return Error_NoneMessage;
  }
}

EMCPError Package::getPostureTimeCodeCompat(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate) const { 
  assert(_header->category == kCategory_PnsNue);
  if ( test(calc::Package::kUniTimecode) ) { 
    return decode_time_code(hour, minute, second, frame, rate,
      reinterpret_cast<const FrameHeaderV2_0_0_1 *>(_header)->timecode);
  }
  else { 
    return Error_NoneMessage;
  }
}

EMCPError Package::getPostureTime(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond) const {
  assert(_header->category == kCategory_PnsNue);
  uint32_t tc = 0;
  auto r = timecode(&tc);
  if ( r == Error_None ) {
    assert(test(calc::Package::kSysTimecode));
    return decode_time_code(hour, minute, second, millisecond, tc);
  } else {
    return r;
  }
}

EMCPError Package::getPostureTimeCode(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate) const {
  assert(_header->category == kCategory_PnsNue);
  uint32_t tc = 0;
  auto r = timecode(&tc);
  if ( r == Error_None ) {
    assert(test(calc::Package::kUniTimecode));
    return decode_time_code(hour, minute, second, frame, tc);
  } else {
    return r;
  }
}

EMCPError Package::timecode(uint32_t * tc) const {
  if ( _header->version >= kV2_0_1_0 ) {
    if ( kCategory_PnsNue == reinterpret_cast<FrameHeaderV2_0_1_0 *>(_header)->category ) {
      auto offset = reinterpret_cast<FrameHeaderV2_0_1_0 *>(_header)->size_of_block *
        reinterpret_cast<FrameHeaderV2_0_1_0 *>(_header)->number_of_sensors;
      *tc = *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(_header + 1) + offset);
      return Error_None;
    } else {
      return Error_NotSupported;
    }
  } else {
    return Error_NoneMessage;
  }
}

Parser::Parser(PackageArrivedCallback callback)
  : _bytes()
  , _callback(callback) { }
Parser::~Parser() { }
int Parser::parseWithoutCache(const Buffer & buffer) {
  if ( buffer.size() > sizeof(FrameHeader) ) {
    int sizeHandled = 0;
    auto & hdr = static_cast<const FrameHeader &>(buffer);
    if ( (kCalcBeginTag == hdr.token1)
      && (kCalcEndTag == hdr.token2) ) {
      std::shared_ptr<Package> frm = nullptr;
      if ( hdr.version >= kV2_0_0_0 ) {
        frm = std::make_shared<Package>(hdr);
        if ( frm->init(buffer.data(buffer.size()), buffer.size()) ) {
          sizeHandled += frm->size();
          _callback(frm);
        }
      } else {
        sizeHandled += (hdr.data_size + (sizeof(FrameHeader)));
      }
    } else {
      ++sizeHandled;
    }
    return sizeHandled;
  } else {
    // data is not full [7/15/2022 brian.wang]
    return 0;
  }

}
void Parser::parse(const Buffer & buffer) {
  auto pos = _bytes.size();
  _bytes.resize(pos + buffer.size());
  buffer.copyTo(&_bytes[pos], buffer.size());

  std::size_t index;
  for ( index = 0; index < _bytes.size(); index ) {
    auto hdr = reinterpret_cast<FrameHeader *>(&_bytes[index]);
    if ( (kCalcBeginTag == hdr->token1)
      && (kCalcEndTag == hdr->token2) ) {
      if ( hdr->version._version._major <= 2 ) {
        std::shared_ptr<Package> frm = nullptr;
        // 仅支持主版本为2的中间数据 [3/7/2024 Brian.Wang]
        if ( hdr->version >= kV2_0_0_0 ) {
          frm = std::make_shared<Package>(*hdr);
          if ( frm->init(&_bytes[pos], buffer.size()) ) {
            index += frm->size();
            _callback(frm);
          } else {
            ++index;
          }
        } else {
          index += (hdr->data_size + (sizeof(FrameHeader)));
        }
      } else {
        ++index;
      }
    } else {
      ++index;
    }
  }
  _bytes.erase(0, index);
}

}
}