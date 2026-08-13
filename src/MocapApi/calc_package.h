#pragma once

#include "libdu.h"
#include <vector>
#include <memory>
#include <list>
#include <mutex>
#include "data_version"
#include "MocapApi.h"

namespace MocapApi {
#include "calc_types.h"
namespace calc {
enum {
  kCalcBeginTag = 0xDCCF,
  kCalcEndTag = 0xECCF,
};
using namespace libdu;

class Package {
public:

  Package(const FrameHeader & header_);

  ~Package();

  bool init(const void * pbData, size_t cbData);

  enum TestFlag {
    kBodyPartPosition,
    kBodyPartDisplacementSpeed,
    kBodyPartPosture,
    kSensorModulePosture,
    kPNLabSensorQuaternion = kSensorModulePosture,
    kSensorModuleAngularVelocity,
    kPNLabSensorAngularVelocity = kSensorModuleAngularVelocity,
    kSensorModuleAcceleratedVelocity,
    kPNLabSensorAcceleratedVelocity = kSensorModuleAcceleratedVelocity,
    kPNLabGroupToken,
    kPNLabSensorId,
    kPNLabLostFlag,
    kPNLabSensorMagnetism,
    kPNLabSensorTemperature,
    kUniTimecode,
    kSysTimecode,
  };

  uint32_t avatarIndex() const;

  const char * avatarName() const;

  uint32_t frameIndex() const;

  bool test(TestFlag flag) const;

  bool fromPNL() const;

  bool fromPNS() const;

  std::size_t count() const;

  std::size_t numberOfEntites() const {
    return count();
  }

  class iterator {
  public:
    iterator();

    iterator(const iterator & other);

    iterator & operator = (const iterator & other);

    iterator(const iterator && other);

    iterator & operator = (const iterator && other);

    ~iterator();

    void getSensorModulePosture(float * x, float * y, float * z, float * w) const;

    void getSensorModuleAngularVelocity(float * x, float * y, float * z) const;

    void getSensorModuleAcceleratedVelocity(float * x, float * y, float * z) const;

    void getBodyPartPosition(float * x, float * y, float * z);

    void getBodyPartDisplacementSpeed(float * x, float * y, float * z);

    void getBodyPartPosture(float * x, float * y, float * z, float * w);

    void getSensorId(uint32_t * id) const;

    void getSensorMagnetism(float * x, float * y, float * z);

    void getSensorTemperature(float * temperature);

    void getPostureTime(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond);
    void getPostureTimeCode(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate);

    iterator & operator++();

    bool operator!=(const iterator &) const;

    iterator operator*() const;

  private:
    friend class Package;

    const uint8_t * _data;
    const Package * _package;
  };

  iterator begin() const;

  iterator end() const;

  size_t size() const;

  const DataVersion & dataVersion() const;

  EMCPError getPostureTimeCompat(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond) const;

  EMCPError getPostureTimeCodeCompat(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate) const;

  EMCPError getPostureTime(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * millisecond) const;

  EMCPError getPostureTimeCode(uint32_t * hour, uint32_t * minute, uint32_t * second, uint32_t * frame, uint32_t * rate) const;

private:
  friend class iterator;

  FrameHeader * _header;
  size_t _blockSize;

  std::unique_ptr<size_t> bone_index;
  std::unique_ptr<size_t> sensor_quat;
  std::unique_ptr<size_t> sensor_gyro;
  std::unique_ptr<size_t> sensor_acc;
  std::unique_ptr<size_t> joint_velo;
  std::unique_ptr<size_t> joint_posi;
  std::unique_ptr<size_t> bone_q;
  std::unique_ptr<size_t> lost;
  std::unique_ptr<size_t> sensor_mag;
  std::unique_ptr<size_t> sensor_temp;
  std::unique_ptr<size_t> sensorId;
  std::unique_ptr<size_t> timestamp;

private:
  bool test_pns(TestFlag flag) const;
  bool test_pnl(TestFlag flag) const;

  size_t calcBlockSize(const FrameHeader & header_);

  size_t calcBlockSizeForPNS(const FrameHeader & header_);
  size_t calcBlockSizeForPNL(const FrameHeader & header_);

  EMCPError timecode(uint32_t * tc) const;
};

using PackageArrivedCallback = std::function<void(std::shared_ptr<Package> package)>;

class Parser {
public:
  Parser(PackageArrivedCallback callback);

  ~Parser();

  int parseWithoutCache(const Buffer & buffer);

  void parse(const Buffer & buffer);

private:
  std::string _bytes;
  PackageArrivedCallback _callback;

  Parser(const Parser & other) = delete;

  Parser & operator= (const Parser & other) = delete;

  Parser(Parser && other) = delete;

  Parser & operator= (Parser && other) = delete;
};


}
}

namespace libdu {
template<>
struct is_reinterpretable_class<MocapApi::calc::FrameHeader>
  : public std::true_type { };
}