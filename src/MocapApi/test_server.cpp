#include <iostream>
#include <uv.h>
#include <boost/asio.hpp>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <conio.h>

void verify(bool r, const char* message_) 
{
    if (r) {
        return;
    }
    else {
        std::cout << message_ << std::endl;
        throw std::runtime_error("");
    }
}

#define VERIFY(r) \
verify((r), #r)

void uv_connection_callback(::uv_stream_t* server, int status) 
{
    auto callback = reinterpret_cast<std::function<void(int)>*>(server->data);
    (*callback)(status);
}

void uv_timer_callback(uv_timer_t* handle) 
{
    auto callback = reinterpret_cast<std::function<void(void)>*>(handle->data);
    (*callback)();
}

void uv_write_callback(::uv_write_t* req, int status) 
{
    VERIFY(status == 0);
    delete [] reinterpret_cast<char*> (req->data);
}

void writeText(std::ifstream& ifstrm, const char* ifpath) 
{
    std::filesystem::path binPath(ifpath);
    binPath.replace_extension(".txt");

    std::ofstream ofstrm(binPath);
    while (ifstrm) {
        uint32_t size = 0;
        ifstrm.read(reinterpret_cast<char *>(&size), sizeof(size));
        if (ifstrm.gcount() == sizeof(size)) {
            std::string bytes;
            bytes.resize(size);
            ifstrm.read(bytes.data(), bytes.size());
            bytes.resize(ifstrm.gcount());
            for (auto c : bytes) {
                ofstrm << std::hex << std::setw(2) << std::setfill('0') << std::right << static_cast<uint32_t>(static_cast<unsigned char>(c)) << " ";
            }
            ofstrm << std::endl;
        }
    }
}

int main(int argc, char ** argv) 
{
    ::uv_loop_t loop = {0};
    VERIFY(0 == ::uv_loop_init(&loop));

    ::uv_tcp_t server = { 0 };
    ::uv_tcp_t client = { 0 };
    ::uv_timer_t timer = { 0 };
    std::ifstream ifstrm(argv[1], std::ios::binary);
#if 0
    writeText(ifstrm, argv[1]);
#endif

#if 1
    VERIFY(0 == ::uv_tcp_init_ex(&loop, &server, AF_UNSPEC));
    boost::asio::ip::tcp::endpoint addr(boost::asio::ip::address_v4::from_string("127.0.0.1"), 7004);
    VERIFY(0 == ::uv_tcp_bind(&server, addr.data(), 0));
    int count = 0;
    std::function<void(void)> timerHandler = [&] {
        if (ifstrm) {

            std::cout << "����һ����������..." << std::endl;
            ::getch();

            uint32_t size = 0;
            ifstrm.read(reinterpret_cast<char*>( & size), sizeof(size));
            uv_buf_t buf;
            buf.len = size;
            buf.base = new char[size];
            ifstrm.read(buf.base, buf.len);

            auto req = new ::uv_write_t;
            req->data = buf.base;
            ::uv_write(req, reinterpret_cast<::uv_stream_t*>(&client), &buf, 1, uv_write_callback);
        }
        else {
            if (++count < 3) {
                std::cout << "�˳�������" << count << std::endl;
            }
            else {
                std::cout << "�˳�" << std::endl;
                ::uv_stop(&loop);
            }
        }
    };
    VERIFY(0 == ::uv_timer_init(&loop, &timer));
    timer.data = reinterpret_cast<void*>(&timerHandler);
    VERIFY(0 == ::uv_tcp_init_ex(&loop, &client, AF_UNSPEC));
    std::function<void(int status)> connectionHandler = [&] (int status) {
        VERIFY(0 == status);
        VERIFY(0 == ::uv_accept(reinterpret_cast<uv_stream_t*>(&server), reinterpret_cast<uv_stream_t*>(&client)));
        ::uv_timer_start(&timer, &uv_timer_callback, 1000, 1000);
    };
    server.data = reinterpret_cast<void*>(&connectionHandler);
    VERIFY(0 == ::uv_listen(reinterpret_cast<uv_stream_t*>(&server) , 1, &uv_connection_callback));




    ::uv_run(&loop, UV_RUN_DEFAULT);

    
#endif
    return 0;
}