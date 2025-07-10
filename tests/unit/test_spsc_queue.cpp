#include "core/spsc_queue.hpp"
#include <gtest/gtest.h>
#include <thread>

using namespace mdp;

TEST(SPSCQueue, PushPop) {
    SPSCQueue<int, 8> q;
    EXPECT_TRUE(q.empty());

    EXPECT_TRUE(q.try_push(42));
    EXPECT_FALSE(q.empty());

    int val = 0;
    EXPECT_TRUE(q.try_pop(val));
    EXPECT_EQ(val, 42);
    EXPECT_TRUE(q.empty());
}

TEST(SPSCQueue, Full) {
    SPSCQueue<int, 4> q;  // capacity 4, but usable slots = 3 (one sentinel)
    EXPECT_TRUE(q.try_push(1));
    EXPECT_TRUE(q.try_push(2));
    EXPECT_TRUE(q.try_push(3));
    EXPECT_FALSE(q.try_push(4));  // full
}

TEST(SPSCQueue, EmptyPop) {
    SPSCQueue<int, 4> q;
    int val = 0;
    EXPECT_FALSE(q.try_pop(val));
}

TEST(SPSCQueue, Wraparound) {
    SPSCQueue<int, 4> q;

    for (int round = 0; round < 10; ++round) {
        EXPECT_TRUE(q.try_push(round * 3));
        EXPECT_TRUE(q.try_push(round * 3 + 1));
        EXPECT_TRUE(q.try_push(round * 3 + 2));

        int val;
        EXPECT_TRUE(q.try_pop(val));
        EXPECT_EQ(val, round * 3);
        EXPECT_TRUE(q.try_pop(val));
        EXPECT_EQ(val, round * 3 + 1);
        EXPECT_TRUE(q.try_pop(val));
        EXPECT_EQ(val, round * 3 + 2);
    }
}

TEST(SPSCQueue, ConcurrentProducerConsumer) {
    constexpr size_t N = 100'000;
    SPSCQueue<uint64_t, 1024> q;

    std::thread producer([&]() {
        for (uint64_t i = 0; i < N; ++i) {
            while (!q.try_push(i)) {
                std::this_thread::yield();
            }
        }
    });

    std::thread consumer([&]() {
        uint64_t expected = 0;
        while (expected < N) {
            uint64_t val;
            if (q.try_pop(val)) {
                EXPECT_EQ(val, expected);
                ++expected;
            } else {
                std::this_thread::yield();
            }
        }
    });

    producer.join();
    consumer.join();
}
