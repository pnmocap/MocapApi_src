#pragma once
namespace mocapapi {
namespace sender {
class Package;
class Marker {
public:
  Marker();
  ~Marker();
  int id(void) const;
  void setPostion(float x, float y, float z, std::shared_ptr<Package> package);
  void setQuality(float quality, std::shared_ptr<Package> package);
};
} // namespace sender
} // namespace mocapapi