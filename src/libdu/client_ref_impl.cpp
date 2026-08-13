#include "client_ref_impl.h"
#include <cassert>

namespace libdu {

    ClientRef::Impl::Impl(protocol::RemoteClient remoteClient_) 
        : _remoteClient(std::move(remoteClient_))
        , _address{0}
        , _port(0)
    {
        init();
    }

    void ClientRef::Impl::init() 
    {
        auto & ep = _remoteClient.getEndpoint();
        _port = ep.port();
        auto ipstr = ep.address().to_string();
        assert(ipstr.size() <= 16);
#ifdef WIN32
        ::strcpy_s(_address, ipstr.data());
#else
        ::strcpy(_address, ipstr.data());
#endif
    }

    std::size_t ClientRef::Impl::coreTag(void) const 
    {
        return _remoteClient.tag();
    }

    protocol::RemoteClient ClientRef::Impl::remoteClient(void) const 
    {
        return _remoteClient;
    }

    const std::string & ClientRef::Impl::info(void) const 
    {
        return _remoteClient.info();
    }
}