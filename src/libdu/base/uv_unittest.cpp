#include <gtest/gtest.h>
#include "libdu.h"
#include "uv_wrapper.h"

class Callable 
    : public libdu::uv::Udp::Callable
{
public:

    void recvCallback(const libdu::Buffer&, const libdu::uv::Udp::Endpoint &, int flags) 
    {
        // Brian.Wang todo [27/09/2020] 
        assert(false);
    }

    void errorOnRecvCallback(uint32_t, const libdu::uv::Udp::Endpoint &) 
    {
        // Brian.Wang todo [27/09/2020] 
        assert(false);
    }

    void sendCallback(libdu::uv::Udp::Send send_, int status_) 
    {
#if 0
        // Brian.Wang todo [27/09/2020] 
        assert(false);
#endif
    }

    void errorOnSendCallback(const libdu::uv::Udp::Send &,
        const libdu::uv::Udp::Endpoint &, int) 
    {
#if 0
        // Brian.Wang todo [27/09/2020] 
        assert(false);
#endif
    }

};

TEST(uv, udp) 
{
    libdu::uv::Loop loop;
    libdu::uv::Udp udp_;
    loop.init();
    udp_.init(loop);
    libdu::uv::Udp::Endpoint ep;
    udp_.bind(ep, 0);
    Callable dataReceiver;
    
    udp_.startRecv(dataReceiver, 
        &Callable::recvCallback);
    udp_.stopRecv();

    libdu::uv::Udp::Send send_;
    libdu::MutableBuffer buf;
    buf.append("Hello World!");
    send_.addData(std::move(buf));
    libdu::uv::Udp::Endpoint ept;
    ept.address().from_string("127.0.0.1");
    ept.port(4040);
    send_.addTarget(ept);

    udp_.send(std::move(send_), 
        dataReceiver, &Callable::sendCallback, 
        &Callable::errorOnSendCallback);
    
    loop.runOnce();
    udp_.close();
    loop.run();
}
