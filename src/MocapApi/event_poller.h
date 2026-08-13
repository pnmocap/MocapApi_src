#pragma once
#include "MocapApi.h"
namespace MocapApi {

    struct EVENT_CONTEXT
    {
        MCPEvent_t* pEvent;
        size_t _reserved;
        size_t _size;
//        size_t _offset;
    };

    class AbstractEventPoller 
    {
    public:

        virtual uint32_t countEvents(void) const = 0;

        virtual EMCPError getEvents(EVENT_CONTEXT& event_context) = 0;

    protected:
        virtual ~AbstractEventPoller() = default;

        AbstractEventPoller() = default;

        AbstractEventPoller(const AbstractEventPoller & other) = delete;
                
        AbstractEventPoller& operator= (const AbstractEventPoller & other) = delete;
                
        AbstractEventPoller(AbstractEventPoller && other) = delete;
                
        AbstractEventPoller& operator= (AbstractEventPoller && other) = delete;
    };
}