#pragma once
#include <memory>

namespace mocapapi {
namespace sender {
class Package {
public:
  static std::shared_ptr<Package> createPackage(uint32_t packageIndex,
                                                double timecode);
};

} // namespace sender
} // namespace mocapapi