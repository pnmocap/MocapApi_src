#ifndef _HAS_ENDPOINT_HPP_
#define _HAS_ENDPOINT_HPP_
#pragma warning (push)
#pragma warning(disable:4996)
#include <boost/asio.hpp>

namespace boostex {
    std::size_t hash(const boost::asio::ip::udp::endpoint & endpoint_);
    std::size_t hash(const boost::asio::ip::address_v4 & address_);
}

#pragma warning (pop)
#endif  // _HAS_ENDPOINT_HPP_ [8/13/2018 Brian.Wang]