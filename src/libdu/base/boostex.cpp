#include "boostex.h"

namespace boostex {
    std::size_t hash(const boost::asio::ip::udp::endpoint & endpoint_)
    {
        const auto & addr_ = endpoint_.address();
        auto v = addr_.to_v4().to_ulong();
        std::size_t h = v;
        h = h << 16;
        h |= endpoint_.port();
        return v;
    }

    std::size_t hash(const boost::asio::ip::address_v4 & address_) 
    {
        return address_.to_ulong();
    }

}