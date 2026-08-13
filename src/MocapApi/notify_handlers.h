#pragma once
#include "json_message.hpp"
#include "event_poller.h"

namespace MocapApi {

    class CMCPApplication;

    class NotifyBase 
    {
    public:
        NotifyBase(EMCPNotify type_, 
            std::unique_ptr<MocapApi::JSON_MESSAGE> message);

        ~NotifyBase();

        EMCPNotify type() const 
        {
            return _type;
        }

    protected:
        const MocapApi::JSON_MESSAGE& message(void) const;
        void update(std::unique_ptr<MocapApi::JSON_MESSAGE> message);

    private:
        std::unique_ptr<MocapApi::JSON_MESSAGE> _message;
        const EMCPNotify _type;
    };

    class NotifyHandler
        : public AbstractJsonHandler 
        , public AbstractEventPoller
    {
    public:
        explicit NotifyHandler(CMCPApplication * application_);

        ~NotifyHandler();

        NotifyHandler(const NotifyHandler & other) = delete;
                
        NotifyHandler& operator= (const NotifyHandler & other) = delete;
                
        NotifyHandler(NotifyHandler && other) = delete;
                
        NotifyHandler& operator= (NotifyHandler && other) = delete;

        class Impl;

        Impl* impl() const;

    protected:

        // override AbstractJsonHandler [4/3/2023 Brian.Wang]
        void operator ()(MocapApi::JSON_MESSAGE&) override final;

        // override AbstractEventPoller [4/3/2023 Brian.Wang]
        uint32_t countEvents(void) const override final;

        EMCPError getEvents(EVENT_CONTEXT& event_context) override final;

    private:
        std::unique_ptr<Impl> _impl;
    };
}