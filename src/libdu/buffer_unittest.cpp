#include <uv.h>
#include <stdlib.h>  
#include "libdu.h"
#include <unittest/test_with_memory_check.hpp>

class Foo 
{
public:
    class Impl 
    {};

    Foo();

    Foo(const Foo & other);

    Foo & operator=(const Foo & other);

private:
    std::unique_ptr<Impl> _impl;
};

struct FooT {
    int abc;

};
TEST(bufer, test0) 
{
    libdu::MutableBuffer buf;
    buf.append(uint8_t(255));
    buf.append(int(4));
}

TEST(bufer, test1) 
{
    libdu::MutableBuffer buf(256);
    static_cast<int&>(buf[0]) = 18;

    ASSERT_TRUE(buf);

    libdu::Buffer cbuf(std::move(buf));

    ASSERT_EQ(static_cast<int>(cbuf[0]), 18);

#if 0
    Foo foo;
    static_cast<Foo>(buf[0]) = foo;

    FooT fooT;

    static_cast<FooT>(buf[0]) = fooT;
#endif

    ASSERT_FALSE(buf);
}