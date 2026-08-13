#pragma once
#include "MocapApi.h"
#include "package_cache.h"
#include <unordered_map>

namespace MocapApi {

    class CMCPSensorModule;

    struct MCPEvent_t;
    struct EVENT_CONTEXT;

    namespace bvh {
        class PackageBase;
    }

    namespace calc {
        class Package;
    }

    namespace tracker {
        class TrackerBase;
    }

    class SensorModuleEventBuilder
        : public PackageCache::AbstractHandler
    {
    public:

        SensorModuleEventBuilder();

        ~SensorModuleEventBuilder();

        int build(double dfTime, MCPEvent_t * pEvent, uint32_t evIndex, uint32_t unEvents);

        EMCPError build(double dfTime, EVENT_CONTEXT& event_context);

        // override PackageCache::AbstractHandler [5/21/2021 brian.wang]

        void operator()(std::shared_ptr<bvh::PackageBase> bvh_) override final;

        void operator()(std::shared_ptr<const calc::Package> calc_) override final;

        void operator()(std::shared_ptr<tracker::TrackerBase> tracker_) override final;

        void operator()(std::shared_ptr<alice::MocapCacheNecessary> alice_) override final;

        SensorModuleEventBuilder(const SensorModuleEventBuilder & other) = delete;
                
        SensorModuleEventBuilder& operator= (const SensorModuleEventBuilder & other) = delete;
                
        SensorModuleEventBuilder(SensorModuleEventBuilder && other) = delete;
                
        SensorModuleEventBuilder& operator= (SensorModuleEventBuilder && other) = delete;

    private:
        std::shared_ptr<const bvh::PackageBase> _bvhPackage;
        std::shared_ptr<const calc::Package> _calcPackage;
        std::shared_ptr<const tracker::TrackerBase> _trackerPackage;
        std::unordered_map<uint32_t, std::shared_ptr<CMCPSensorModule>> _mapSensorModules;
    };

}