#pragma once
#include "uv_wrapper.h"
#include <list>

namespace libdu {
    namespace base {

        class AsyncTaskQueue 
            : public uv::Async::Callable
        {
        public:
            AsyncTaskQueue();

            ~AsyncTaskQueue();

            void open(uv::Loop & loop);

            using Closure = std::function<void(void)>;

            void queue(Closure task);

            void close(void);

            AsyncTaskQueue(const AsyncTaskQueue & other) = delete;
                    
            AsyncTaskQueue& operator= (const AsyncTaskQueue & other) = delete;
                    
            AsyncTaskQueue(AsyncTaskQueue && other) = delete;
                    
            AsyncTaskQueue& operator= (AsyncTaskQueue && other) = delete;

        private:
            uv::Async _async;
            std::mutex _mutexJobList;
            std::list<Closure> _jobList;

            void handleJobs(uv::Async & );
        };
    }
}