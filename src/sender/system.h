#pragma once
#include <memory>

namespace mocapapi {
namespace sender {
class Package;
class Marker;
class Rigidbody;
class Imu;
class Pwr;
class Prop;
class MocapSuit;
class Avatar;

class System {
public:
  System();
  ~System();
  std::shared_ptr<Marker> addMarker(int id, std::shared_ptr<Package> package);
  std::shared_ptr<Marker> getMarker(int id);
  std::shared_ptr<Rigidbody> addRigidbody(int id,
                                          std::shared_ptr<Package> package);
  std::shared_ptr<Rigidbody> getRigidbody(int id);
  std::shared_ptr<Imu> addImu(int id, std::shared_ptr<Package> package);
  std::shared_ptr<Imu> getImu(int id);
  std::shared_ptr<Pwr> addPwr(int id, std::shared_ptr<Package> package);
  std::shared_ptr<Pwr> getPwr(int id);
  std::shared_ptr<Prop> addProp(int id, std::shared_ptr<Package> package);
  std::shared_ptr<Prop> getProp(int id);
  std::shared_ptr<MocapSuit> addMocapSuit(int id,
                                          std::shared_ptr<Package> package);
  std::shared_ptr<MocapSuit> getMocapSuit(int id);
  std::shared_ptr<Avatar> addAvatar(int id, std::shared_ptr<Package> package);
  std::shared_ptr<Avatar> getAvatar(int id);
};
} // namespace sender
} // namespace mocapapi