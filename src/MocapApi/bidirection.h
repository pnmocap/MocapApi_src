#pragma once
#include <cstdint>
#include <string>
#include <memory>
#include <libdu.h>
#include "MocapApi.h"
#include "json_message.hpp"
#include "event_poller.h"

namespace MocapApi
{
    class Socket;
    class CMCPCommand;
    using namespace libdu;

    namespace bidirection {
        enum {
            kBeginTag = 0XD4DF,
            kEndTag = 0xE4DF,
            kJsonTag = 0X004A,
        };

        class Message {
        public:
            Message();

            ~Message();

            void setContents(const std::string& bytes);

            void assemble(uint16_t	subTag);

            size_t size(void) const 
            {
                return kFrameSize + _contentsSize;
            }

            bool checkTail(void) const;

            static const uint32_t kFrameSize;

            uint16_t    _beginTag;
            uint16_t    _subTag;
            uint32_t    _contentsSize;
            uint8_t     _contents[0];
        };

        class MessagePort
            : public AbstractJsonHandler
            , public AbstractEventPoller
        {
        public:

            explicit MessagePort(std::shared_ptr<Socket> socket_);

            ~MessagePort();

            void queuedCommand(std::shared_ptr<CMCPCommand> cmd);

            uint32_t countEvents() const override final;

            EMCPError getEvents(EVENT_CONTEXT& event_context) override final;

            class Impl;

            Impl* impl() const;

            MessagePort(const MessagePort& other) = delete;

            MessagePort& operator= (const MessagePort& other) = delete;

            MessagePort(MessagePort&& other) = delete;

            MessagePort& operator= (MessagePort&& other) = delete;

        private:
            std::unique_ptr<Impl> _impl;

            // override AbstractJsonHandler [3/31/2023 Brian.Wang]
            void operator ()(MocapApi::JSON_MESSAGE&) override final;
        };
    }
}

namespace libdu {
    template<>
    struct is_reinterpretable_class<MocapApi::bidirection::Message>
        : public std::true_type
    {
    };
}

