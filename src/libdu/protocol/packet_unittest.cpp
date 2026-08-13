#include "packet.h"
#include <unittest/test_with_memory_check.hpp>
#include <random>
using namespace libdu;
using namespace libdu::protocol;


TEST(packet, test) 
{
    const char data[] = "ABCDEFGHIGKLMNOPQRSTUVWXYZabcdefghigklmnopqrstuvwxyz0123456789~!@#$%^&*()-_=+{[}]\\|,<.>/?";
    Buffer buf = create_unversal_data_packet(0x128, data, sizeof(data));
    ASSERT_EQ(2, get_packet_frame_number_size(buf));
    ASSERT_EQ('D', get_packet_frme_tag(buf));
    ASSERT_TRUE(get_data_from_unversal_packet(buf) == data);
}

template<typename Value, std::size_t Size>
std::vector<Value> generate_packet(void) 
{
    std::vector<Value> r;
    r.reserve(Size);
    std::random_device rd;  // 将用于为随机数引擎获得种子
    std::mt19937 gen(rd()); // 以播种标准 mersenne_twister_engine
    std::uniform_int_distribution<Value> dis;
    for (std::size_t i = 0; i < Size; ++i){
        r.push_back(dis(gen));
    }
    return std::move(r);
}

TEST(packet, large_packet) 
{
    const std::vector<uint32_t> data = generate_packet<uint32_t, libdu::protocol::kMinMtu * 2>();


    int fn = 0;
    auto packets = create_unversal_data_packets(
        [&] { 
        return ++fn; 
    }, data.data(), data.size() * sizeof(uint32_t));
    auto targetBuf = get_data_from_part_unversal_packets(packets);
    ASSERT_TRUE(targetBuf == data);
}