#pragma once

#include <memory>

namespace MocapApi {

    namespace bvh {
        class PackageBase;
    }

    namespace calc {
        class Package;
    }

    namespace alice {
        struct MocapCacheNecessary;
    }

    namespace tracker {
        class TrackerBase;
    }

    class PackageCache
    {
    public:

        class AbstractHandler
        {
        public:
            virtual void operator()(std::shared_ptr<bvh::PackageBase> bvh_) = 0;

            virtual void operator()(std::shared_ptr<const calc::Package> calc_) = 0;

            virtual void operator()(std::shared_ptr<tracker::TrackerBase> tracker_) = 0;

            virtual void operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_) = 0;

            virtual ~AbstractHandler() = default;
        };

        class AbstractCounter 
        {
        public:
            virtual std::size_t operator()(std::shared_ptr<bvh::PackageBase> bvh_) = 0;

            virtual std::size_t operator()(std::shared_ptr<const calc::Package> calc_) = 0;

            virtual std::size_t operator()(std::shared_ptr<tracker::TrackerBase> tracker_) = 0;

            virtual std::size_t operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_) = 0;

            virtual ~AbstractCounter() = default;
        };

        static std::shared_ptr<PackageCache> createEventCache(std::shared_ptr<PackageCache> avatarEventCache = nullptr);

        static std::shared_ptr<PackageCache> createEventsCache(std::shared_ptr<PackageCache> avatarEventCache = nullptr);

        virtual ~PackageCache() = default;

        virtual void cache(std::shared_ptr<bvh::PackageBase> package) = 0;

        virtual void cache(std::shared_ptr<calc::Package> package) = 0;

        virtual void cache(std::shared_ptr<tracker::TrackerBase> package) = 0;

        virtual void cache(std::shared_ptr<alice::MocapCacheNecessary> package) = 0;

        virtual bool peekEventTime(double & time, std::size_t * pNumberOfEvents = nullptr) = 0;

        virtual std::size_t countEvents(AbstractCounter & peeper) = 0;

        virtual bool handle(AbstractHandler & handler_) = 0;

        PackageCache(const PackageCache & other) = delete;
                
        PackageCache& operator= (const PackageCache & other) = delete;
                
        PackageCache(PackageCache && other) = delete;
                
        PackageCache& operator= (PackageCache && other) = delete;

    protected:

        PackageCache() = default;
    };

}