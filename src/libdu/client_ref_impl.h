#pragma once
#include "libdu.h"
#include "protocol/server.h"

namespace libdu {

    class ClientRef::Impl 
        : public std::enable_shared_from_this<ClientRef::Impl>
    {
    public:

        explicit Impl(protocol::RemoteClient remoteClient_);

        Impl(const Impl & other) = delete;
                
        Impl& operator= (const Impl & other) = delete;
                
        Impl(Impl && other) = delete;
                
        Impl& operator= (Impl && other) = delete;

        std::size_t coreTag(void) const;

        protocol::RemoteClient remoteClient(void) const;

        IP_V4_ADDRESS_STRING _address;
        uint16_t _port;

        const std::string & info(void) const;

    private:
        protocol::RemoteClient _remoteClient;

        void init();
    };
}