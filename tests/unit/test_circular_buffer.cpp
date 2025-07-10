#include "window/circular_buffer.hpp"
#include <gtest/gtest.h>

using namespace mdp;

TEST(CircularBuffer, PushAndAccess) {
    CircularBuffer<int, 4> buf;
    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.size(), 0u);

    buf.push(10);
    buf.push(20);
    buf.push(30);

    EXPECT_EQ(buf.size(), 3u);
    EXPECT_FALSE(buf.full());
    EXPECT_EQ(buf[0], 10);
    EXPECT_EQ(buf[1], 20);
    EXPECT_EQ(buf[2], 30);
    EXPECT_EQ(buf.front(), 10);
    EXPECT_EQ(buf.back(), 30);
}

TEST(CircularBuffer, Full) {
    CircularBuffer<int, 4> buf;
    buf.push(1);
    buf.push(2);
    buf.push(3);
    buf.push(4);

    EXPECT_TRUE(buf.full());
    EXPECT_EQ(buf.size(), 4u);
}

TEST(CircularBuffer, Overflow) {
    CircularBuffer<int, 4> buf;
    buf.push(1);
    buf.push(2);
    buf.push(3);
    buf.push(4);
    buf.push(5);  // overwrites oldest

    EXPECT_EQ(buf.size(), 4u);
    EXPECT_EQ(buf[0], 2);  // oldest is now 2
    EXPECT_EQ(buf[1], 3);
    EXPECT_EQ(buf[2], 4);
    EXPECT_EQ(buf[3], 5);
    EXPECT_EQ(buf.front(), 2);
    EXPECT_EQ(buf.back(), 5);
}

TEST(CircularBuffer, MultipleOverflows) {
    CircularBuffer<int, 3> buf;
    for (int i = 0; i < 100; ++i) {
        buf.push(i);
    }

    EXPECT_EQ(buf.size(), 3u);
    EXPECT_EQ(buf[0], 97);
    EXPECT_EQ(buf[1], 98);
    EXPECT_EQ(buf[2], 99);
}

TEST(CircularBuffer, Clear) {
    CircularBuffer<int, 4> buf;
    buf.push(1);
    buf.push(2);
    buf.clear();

    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.size(), 0u);
}
