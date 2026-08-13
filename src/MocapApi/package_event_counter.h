#pragma once

#include "package_cache.h"
#include <unordered_set>

namespace MocapApi 
{
    class PackageEventCounter 
        : public PackageCache::AbstractCounter
    {
    public:

        PackageEventCounter();

        ~PackageEventCounter();

        // override PackageCache::AbstractCounter [5/21/2021 brian.wang]
        std::size_t operator()(std::shared_ptr<bvh::PackageBase> bvh_) override final;

        std::size_t operator()(std::shared_ptr<const calc::Package> calc_) override final;

        std::size_t operator()(std::shared_ptr<tracker::TrackerBase> tracker_) override final;

        std::size_t operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_) override final;

        PackageEventCounter(const PackageEventCounter & other) = delete;
                
        PackageEventCounter& operator= (const PackageEventCounter & other) = delete;
                
        PackageEventCounter(PackageEventCounter && other) = delete;
                
        PackageEventCounter& operator= (PackageEventCounter && other) = delete;

        std::unordered_set<uint32_t> _sensors;
    };
}