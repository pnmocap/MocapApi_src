#include "package_event_counter.h"
#include <cassert>
#include "calc_package.h"

using namespace MocapApi;

PackageEventCounter::PackageEventCounter() 
    : _sensors()
{}

PackageEventCounter::~PackageEventCounter() 
{}

std::size_t PackageEventCounter::operator()(std::shared_ptr<bvh::PackageBase> bvh_)
{
    return 1;
}

std::size_t PackageEventCounter::operator()(std::shared_ptr<const calc::Package> calc_)
{
    if (calc_->fromPNL()) {
        for (const auto & iter : *calc_){
            uint32_t sensorId;
            iter.getSensorId(&sensorId);
            _sensors.insert(sensorId);
            
        }
        return _sensors.size();
    }
    else {
        return 1;
    }
}

std::size_t PackageEventCounter::operator()(std::shared_ptr<tracker::TrackerBase> tracker_)
{
    return 1;
}

std::size_t PackageEventCounter::operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_)
{
    return 1;
}