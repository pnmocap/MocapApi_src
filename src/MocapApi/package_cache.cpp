#include "package_cache.h"
#include <cassert>
#include <ctime>
#include <mutex>
#include <list>
#include "bvh_application.h"
#include "calc_package.h"
#include "tracker_application.h"
#include "alice_package.h"

namespace MocapApi {

    class PackagesCacheImpl;

    class PackageCacheImpl
        : public PackageCache
    {
    public:
        PackageCacheImpl();

        void cache(std::shared_ptr<bvh::PackageBase> package) override final;

        void cache(std::shared_ptr<calc::Package> package) override final;

        void cache(std::shared_ptr<tracker::TrackerBase> package) override final;

        void cache(std::shared_ptr<alice::MocapCacheNecessary> package) override final;

        bool peekEventTime(double& time, std::size_t* pNumberOfEvents) override final;

        bool handle(AbstractHandler& handler_) override final;

        std::size_t countEvents(AbstractCounter& peeper) override final;

        void move(PackagesCacheImpl& other);

    private:
        friend class PackagesCacheImpl;

        // Each package type uses a FIFO queue so that rapid back-to-back
        // packets are not silently overwritten before the caller drains them.
        template<typename T>
        using Queue = std::list<std::pair<double, std::shared_ptr<T>>>;

        std::mutex _mutexPackage;
        Queue<bvh::PackageBase>       _bvhQueue;
        Queue<calc::Package>          _calcQueue;
        Queue<tracker::TrackerBase>   _trackerQueue;
        Queue<alice::ImuPackage>      _imuQueue;
        Queue<alice::MarkerPackage>   _markerQueue;
        Queue<alice::TrackerPackage>  _aTrackerQueue;
        Queue<alice::RigidbodyPackage> _rigidbodyQueue;
    };

    class PackagesCacheImpl
        : public PackageCache
    {
    public:
        PackagesCacheImpl();

        void cache(std::shared_ptr<bvh::PackageBase> package) override final;

        void cache(std::shared_ptr<calc::Package> package) override final;

        void cache(std::shared_ptr<tracker::TrackerBase> package) override final;

        void cache(std::shared_ptr<alice::MocapCacheNecessary> package) override final;

        bool peekEventTime(double& time, std::size_t* pNumberOfEvents) override;

        bool handle(AbstractHandler& handler_) override final;

        std::size_t countEvents(AbstractCounter& peeper) override final;

        void move(PackageCacheImpl& other);

    private:
        friend class PackageCacheImpl;

        template<typename Package>
        class PackageQueueT
        {
        public:
            PackageQueueT()
                : _mutexPackage()
                , _listPackage()
            {}

            ~PackageQueueT()
            {}

            PackageQueueT(const PackageQueueT& other) = delete;

            PackageQueueT& operator= (const PackageQueueT& other) = delete;

            PackageQueueT(PackageQueueT&& other) = delete;

            PackageQueueT& operator= (PackageQueueT&& other) = delete;

            void cache(std::shared_ptr<Package> package)
            {
                std::unique_lock<std::mutex> lockBvhPackage(_mutexPackage);
                _listPackage.emplace_back(package);
            }

            std::size_t countEvents(AbstractCounter& peeper)
            {
                std::unique_lock<std::mutex> lockBvhPackage(_mutexPackage);
                if (!_listPackage.empty()) {
                    return peeper(_listPackage.front()._package);
                }
                else {
                    return 0;
                }
            }

            bool peekEventTime(double& time, std::size_t* pNumberOfEvents)
            {
                std::unique_lock<std::mutex> lockBvhPackage(_mutexPackage);
                if (!_listPackage.empty()) {
                    auto & p = _listPackage.front();
                    time = p._dfTime;
                    if (nullptr != pNumberOfEvents) {
                        *pNumberOfEvents = p.numberOfEvents();
                    }
                    return true;
                }
                else {
                    if (nullptr != pNumberOfEvents) {
                        *pNumberOfEvents = 0;
                    }
                    return false;
                }
            }

            bool handle(AbstractHandler& handler)
            {
                bool r = false;;
                std::unique_lock<std::mutex> lockBvhPackage(_mutexPackage);
                if (!_listPackage.empty()) {
                    handler(_listPackage.front()._package);
                    _listPackage.pop_front();
                    r = true;
                }
                return r;
            }

            void move(std::shared_ptr<Package> package, double time)
            {
                std::unique_lock<std::mutex> lockBvhPackage(_mutexPackage);
                _listPackage.push_back(PACKAGE(time, package));
            }

            void last(std::shared_ptr<Package>& package, double& time)
            {
                std::unique_lock<std::mutex> lockBvhPackage(_mutexPackage);
                auto& last_ = _listPackage.back();
                package = last_._package;
                time = last_._dfTime;
            }

            struct PACKAGE
            {
                explicit PACKAGE(std::shared_ptr<Package> package)
                    : _dfTime(std::clock() / double(CLOCKS_PER_SEC))
                    , _package(package)
                {}

                PACKAGE(double dfTime, std::shared_ptr<Package> package)
                    : _dfTime(dfTime)
                    , _package(package)
                {}

                ~PACKAGE()
                {}

                PACKAGE(const PACKAGE& other)
                    : _dfTime(other._dfTime)
                    , _package(other._package)
                {}

                PACKAGE& operator= (const PACKAGE& other)
                {
                    _dfTime = other._dfTime;
                    _package = other._package;
                    return *this;
                }

                PACKAGE(PACKAGE&& other)
                    : _dfTime(other._dfTime)
                    , _package(std::move(other._package))
                {
                }

                PACKAGE& operator= (PACKAGE&& other)
                {
                    _dfTime = other._dfTime;
                    _package = std::move(other._package);
                    return *this;
                }

                std::size_t numberOfEvents() const 
                {
                    return _package->numberOfEntites();
                }

                double _dfTime;
                std::shared_ptr<Package> _package;
            };

        private:
            std::mutex _mutexPackage;
            std::list<PACKAGE> _listPackage;
        };

        std::unique_ptr<PackageQueueT<bvh::PackageBase>> _bvhPackageCache;
        std::unique_ptr<PackageQueueT<calc::Package>> _calcPackageCache;
        std::unique_ptr<PackageQueueT<tracker::TrackerBase>> _trackerPackageCache;

        std::unique_ptr<PackageQueueT<alice::MarkerPackage>> _markerPackageCache = nullptr;
        std::unique_ptr<PackageQueueT<alice::ImuPackage>> _imuPackageCache = nullptr;
        std::unique_ptr<PackageQueueT<alice::RigidbodyPackage>> _rigidbodyPackageCache = nullptr;
        std::unique_ptr<PackageQueueT<alice::TrackerPackage>> _aTrackerPackageCache = nullptr;
    };

    std::shared_ptr<PackageCache> PackageCache::createEventCache(std::shared_ptr<PackageCache> avatarEventCache)
    {
        if (nullptr != avatarEventCache) {
            auto avatarEventsCache = std::dynamic_pointer_cast<PackagesCacheImpl>(avatarEventCache);
            if (nullptr != avatarEventsCache) {
                auto rAvatarEventCache = std::make_shared<PackageCacheImpl>();
                rAvatarEventCache->move(*avatarEventsCache);
                return rAvatarEventCache;

            }
            else {
                return avatarEventsCache;
            }
        }
        else {
            return std::make_shared<PackageCacheImpl>();
        }
    }

    std::shared_ptr<PackageCache> PackageCache::createEventsCache(std::shared_ptr<PackageCache> avatarEventCache)
    {
        if (nullptr != avatarEventCache) {
            auto avatarEventCache_ = std::dynamic_pointer_cast<PackageCacheImpl>(avatarEventCache);
            if (nullptr != avatarEventCache_) {
                auto rAvatarEventCache = std::make_shared<PackagesCacheImpl>();
                rAvatarEventCache->move(*avatarEventCache_);
                return rAvatarEventCache;

            }
            else {
                return avatarEventCache;
            }
        }
        else {
            return std::make_shared<PackagesCacheImpl>();
        }
    }


    PackageCacheImpl::PackageCacheImpl() = default;

    void PackageCacheImpl::cache(std::shared_ptr<bvh::PackageBase> package)
    {
        double now = std::clock() / double(CLOCKS_PER_SEC);
        std::unique_lock<std::mutex> lock(_mutexPackage);
        _bvhQueue.emplace_back(now, std::move(package));
    }

    void PackageCacheImpl::cache(std::shared_ptr<calc::Package> package)
    {
        double now = std::clock() / double(CLOCKS_PER_SEC);
        std::unique_lock<std::mutex> lock(_mutexPackage);
        _calcQueue.emplace_back(now, std::move(package));
    }

    void PackageCacheImpl::cache(std::shared_ptr<tracker::TrackerBase> package)
    {
        double now = std::clock() / double(CLOCKS_PER_SEC);
        std::unique_lock<std::mutex> lock(_mutexPackage);
        _trackerQueue.emplace_back(now, std::move(package));
    }

    void PackageCacheImpl::cache(std::shared_ptr<alice::MocapCacheNecessary> package)
    {
        double now = std::clock() / double(CLOCKS_PER_SEC);
        std::unique_lock<std::mutex> lock(_mutexPackage);
        if (auto p = std::dynamic_pointer_cast<alice::ImuPackage>(package)) {
            _imuQueue.emplace_back(now, std::move(p));
        } else if (auto p = std::dynamic_pointer_cast<alice::MarkerPackage>(package)) {
            _markerQueue.emplace_back(now, std::move(p));
        } else if (auto p = std::dynamic_pointer_cast<alice::TrackerPackage>(package)) {
            _aTrackerQueue.emplace_back(now, std::move(p));
        } else if (auto p = std::dynamic_pointer_cast<alice::RigidbodyPackage>(package)) {
            _rigidbodyQueue.emplace_back(now, std::move(p));
        }
    }

    bool PackageCacheImpl::peekEventTime(double& time, std::size_t* pNumberOfEvents)
    {
        std::unique_lock<std::mutex> lock(_mutexPackage);
        bool found = false;
        double earliest = 0.0;
        auto check = [&](auto& q) {
            if (!q.empty() && (!found || q.front().first < earliest)) {
                earliest = q.front().first;
                found = true;
            }
        };
        check(_calcQueue);
        check(_bvhQueue);
        check(_trackerQueue);
        check(_imuQueue);
        check(_markerQueue);
        check(_rigidbodyQueue);
        check(_aTrackerQueue);
        if (found) {
            time = earliest;
            if (pNumberOfEvents) *pNumberOfEvents = 1;
        } else {
            if (pNumberOfEvents) *pNumberOfEvents = 0;
        }
        return found;
    }

    std::size_t PackageCacheImpl::countEvents(AbstractCounter& peeper)
    {
        std::unique_lock<std::mutex> lock(_mutexPackage);
        if (!_calcQueue.empty()) {
            auto pkg = _calcQueue.front().second;
            lock.unlock();
            return peeper(pkg);
        }
        if (!_bvhQueue.empty()) {
            auto pkg = _bvhQueue.front().second;
            lock.unlock();
            return peeper(pkg);
        }
        if (!_trackerQueue.empty()) {
            auto pkg = _trackerQueue.front().second;
            lock.unlock();
            return peeper(pkg);
        }
        return 0;
    }

    bool PackageCacheImpl::handle(AbstractHandler& handler)
    {
        // Pop and dispatch the oldest item from each non-empty queue (one per
        // type per call). The caller should loop while peekEventTime() returns
        // true to drain all queued packets.
        bool r = false;
        std::unique_lock<std::mutex> lock(_mutexPackage);

        if (!_calcQueue.empty()) {
            auto pkg = std::move(_calcQueue.front().second);
            _calcQueue.pop_front();
            lock.unlock();
            handler(pkg);
            r = true;
            lock.lock();
        }
        if (!_bvhQueue.empty()) {
            auto pkg = std::move(_bvhQueue.front().second);
            _bvhQueue.pop_front();
            lock.unlock();
            handler(pkg);
            r = true;
            lock.lock();
        }
        if (!_trackerQueue.empty()) {
            auto pkg = std::move(_trackerQueue.front().second);
            _trackerQueue.pop_front();
            lock.unlock();
            handler(pkg);
            r = true;
            lock.lock();
        }
        if (!_imuQueue.empty()) {
            auto pkg = std::move(_imuQueue.front().second);
            _imuQueue.pop_front();
            lock.unlock();
            handler(pkg);
            r = true;
            lock.lock();
        }
        if (!_markerQueue.empty()) {
            auto pkg = std::move(_markerQueue.front().second);
            _markerQueue.pop_front();
            lock.unlock();
            handler(pkg);
            r = true;
            lock.lock();
        }
        if (!_rigidbodyQueue.empty()) {
            auto pkg = std::move(_rigidbodyQueue.front().second);
            _rigidbodyQueue.pop_front();
            lock.unlock();
            handler(pkg);
            r = true;
            lock.lock();
        }
        if (!_aTrackerQueue.empty()) {
            auto pkg = std::move(_aTrackerQueue.front().second);
            _aTrackerQueue.pop_front();
            lock.unlock();
            handler(pkg);
            r = true;
        }
        return r;
    }

    void PackageCacheImpl::move(PackagesCacheImpl& other)
    {
        // Seed this queue with the most recent item from each events-cache queue.
        std::unique_lock<std::mutex> lock(_mutexPackage);
        if (other._bvhPackageCache) {
            std::shared_ptr<bvh::PackageBase> pkg; double t = 0.0;
            other._bvhPackageCache->last(pkg, t);
            if (pkg) _bvhQueue.emplace_back(t, std::move(pkg));
        }
        if (other._calcPackageCache) {
            std::shared_ptr<calc::Package> pkg; double t = 0.0;
            other._calcPackageCache->last(pkg, t);
            if (pkg) _calcQueue.emplace_back(t, std::move(pkg));
        }
        if (other._trackerPackageCache) {
            std::shared_ptr<tracker::TrackerBase> pkg; double t = 0.0;
            other._trackerPackageCache->last(pkg, t);
            if (pkg) _trackerQueue.emplace_back(t, std::move(pkg));
        }
        if (other._imuPackageCache) {
            std::shared_ptr<alice::ImuPackage> pkg; double t = 0.0;
            other._imuPackageCache->last(pkg, t);
            if (pkg) _imuQueue.emplace_back(t, std::move(pkg));
        }
        if (other._markerPackageCache) {
            std::shared_ptr<alice::MarkerPackage> pkg; double t = 0.0;
            other._markerPackageCache->last(pkg, t);
            if (pkg) _markerQueue.emplace_back(t, std::move(pkg));
        }
        if (other._rigidbodyPackageCache) {
            std::shared_ptr<alice::RigidbodyPackage> pkg; double t = 0.0;
            other._rigidbodyPackageCache->last(pkg, t);
            if (pkg) _rigidbodyQueue.emplace_back(t, std::move(pkg));
        }
        if (other._aTrackerPackageCache) {
            std::shared_ptr<alice::TrackerPackage> pkg; double t = 0.0;
            other._aTrackerPackageCache->last(pkg, t);
            if (pkg) _aTrackerQueue.emplace_back(t, std::move(pkg));
        }
    }

    PackagesCacheImpl::PackagesCacheImpl()
        : _bvhPackageCache(nullptr)
        , _calcPackageCache(nullptr)
        , _trackerPackageCache(nullptr)
    {}

    void PackagesCacheImpl::cache(std::shared_ptr<bvh::PackageBase> package)
    {
        if (nullptr == _bvhPackageCache) {
            _bvhPackageCache = std::make_unique<PackageQueueT<bvh::PackageBase>>();
        }
        _bvhPackageCache->cache(package);
    }

    void PackagesCacheImpl::cache(std::shared_ptr<calc::Package> package)
    {
        if (nullptr == _calcPackageCache) {
            _calcPackageCache = std::make_unique<PackageQueueT<calc::Package>>();
        }
        _calcPackageCache->cache(package);
    }

    void PackagesCacheImpl::cache(std::shared_ptr<tracker::TrackerBase> package)
    {
        if (nullptr == _trackerPackageCache) {
            _trackerPackageCache = std::make_unique<PackageQueueT<tracker::TrackerBase>>();
        }
        _trackerPackageCache->cache(package);
    }

    void PackagesCacheImpl::cache(std::shared_ptr<alice::MocapCacheNecessary> package)
    {
        if (auto ptr = std::dynamic_pointer_cast<alice::ImuPackage>(package))
        {
            if (nullptr == _imuPackageCache) {
                _imuPackageCache = std::make_unique<PackageQueueT<alice::ImuPackage>>();
            }
            _imuPackageCache->cache(ptr);
        }
        else if (auto ptr = std::dynamic_pointer_cast<alice::MarkerPackage>(package))
        {
            if (nullptr == _markerPackageCache) {
                _markerPackageCache = std::make_unique<PackageQueueT<alice::MarkerPackage>>();
            }
            _markerPackageCache->cache(ptr);
        }
        else if (auto ptr = std::dynamic_pointer_cast<alice::TrackerPackage>(package))
        {
            if (nullptr == _aTrackerPackageCache) {
                _aTrackerPackageCache = std::make_unique<PackageQueueT<alice::TrackerPackage>>();
            }
            _aTrackerPackageCache->cache(ptr);
        }
        else if (auto ptr = std::dynamic_pointer_cast<alice::RigidbodyPackage>(package))
        {
            if (nullptr == _rigidbodyPackageCache) {
                _rigidbodyPackageCache = std::make_unique<PackageQueueT<alice::RigidbodyPackage>>();
            }
            _rigidbodyPackageCache->cache(ptr);
        }
    }

    bool PackagesCacheImpl::peekEventTime(double& time, std::size_t* pNumberOfEvents)
    {
        if (nullptr != _bvhPackageCache) {
            return _bvhPackageCache->peekEventTime(time, pNumberOfEvents);
        }
        if (nullptr != _calcPackageCache) {
            return _calcPackageCache->peekEventTime(time, pNumberOfEvents);
        }
        if (nullptr != _trackerPackageCache) {
            return _trackerPackageCache->peekEventTime(time, pNumberOfEvents);
        }
        if (nullptr != _markerPackageCache) {
            return _markerPackageCache->peekEventTime(time, pNumberOfEvents);
        }
        if (nullptr != _imuPackageCache) {
            return _imuPackageCache->peekEventTime(time, pNumberOfEvents);
        }
        if (nullptr != _rigidbodyPackageCache) {
            return _rigidbodyPackageCache->peekEventTime(time, pNumberOfEvents);
        }
        if (nullptr != _aTrackerPackageCache) {
            return _aTrackerPackageCache->peekEventTime(time, pNumberOfEvents);
        }

        return false;

    }

    std::size_t PackagesCacheImpl::countEvents(AbstractCounter& peeper)
    {
        if (nullptr != _bvhPackageCache) {
            return _bvhPackageCache->countEvents(peeper);
        }
        if (nullptr != _calcPackageCache) {
            return _calcPackageCache->countEvents(peeper);
        }
        if (nullptr != _trackerPackageCache) {
            return _trackerPackageCache->countEvents(peeper);
        }
        if (nullptr != _markerPackageCache) {
            return _markerPackageCache->countEvents(peeper);
        }
        if (nullptr != _imuPackageCache) {
            return _imuPackageCache->countEvents(peeper);
        }
        if (nullptr != _rigidbodyPackageCache) {
            return _rigidbodyPackageCache->countEvents(peeper);
        }
        if (nullptr != _aTrackerPackageCache) {
            return _aTrackerPackageCache->countEvents(peeper);
        }
        assert(false);
        return 0;
    }

    bool PackagesCacheImpl::handle(AbstractHandler& handler)
    {
        bool r = false;
        if (nullptr != _bvhPackageCache) {
            r = _bvhPackageCache->handle(handler);
        }
        if (nullptr != _calcPackageCache) {
            r = _calcPackageCache->handle(handler);
        }
        if (nullptr != _trackerPackageCache) {
            r = _trackerPackageCache->handle(handler);
        }
        return true;
    }

    void PackagesCacheImpl::move(PackageCacheImpl& other)
    {
        // Take the most recent item from each of other's queues.
        std::unique_lock<std::mutex> lock(other._mutexPackage);
        auto push = [](auto& cache, auto& queue) {
            if (cache && !queue.empty()) {
                auto& back = queue.back();
                cache->move(back.second, back.first);
            }
        };
        push(_bvhPackageCache,       other._bvhQueue);
        push(_calcPackageCache,      other._calcQueue);
        push(_trackerPackageCache,   other._trackerQueue);
        push(_imuPackageCache,       other._imuQueue);
        push(_markerPackageCache,    other._markerQueue);
        push(_rigidbodyPackageCache, other._rigidbodyQueue);
        push(_aTrackerPackageCache,  other._aTrackerQueue);
    }
}
