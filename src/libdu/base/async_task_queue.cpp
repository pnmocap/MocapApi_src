#include "async_task_queue.h"

namespace libdu {
    namespace base {

        AsyncTaskQueue::AsyncTaskQueue()
            : _async()
            , _mutexJobList()
            , _jobList()
        {}

        AsyncTaskQueue::~AsyncTaskQueue() 
        {}

        void AsyncTaskQueue::open(uv::Loop & loop) 
        {
            _async.init(loop, *this, &AsyncTaskQueue::handleJobs);
        }

        void AsyncTaskQueue::queue(Closure task) 
        {
            std::unique_lock<std::mutex> lock_(_mutexJobList);
            _jobList.emplace_back(std::move(task));
            lock_.unlock();
            _async.send();
        }

        void AsyncTaskQueue::close(void) 
        {
            _async.close();
        }

        void AsyncTaskQueue::handleJobs(uv::Async &) 
        {
            std::unique_lock<std::mutex> lockJobQueue(_mutexJobList);
            decltype(_jobList) jobList;
            jobList.swap(_jobList);
            lockJobQueue.unlock();
            for (auto & job : jobList) {
                job();
            }
        }
        
    }
}