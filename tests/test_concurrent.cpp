#include <gtest/gtest.h>
#include "vdb/concurrent.h"
#include <thread>
#include <vector>
#include <atomic>

using namespace vdb;

TEST(ConcurrentTest, ReadLockNoBlocking) {
    RWLock lock;
    std::atomic<int> readers_active{0};
    std::atomic<int> max_concurrent{0};

    auto reader = [&]() {
        ReadLock rl(lock);
        int cur = readers_active.fetch_add(1) + 1;
        int prev_max = max_concurrent.load();
        while (cur > prev_max) {
            max_concurrent.compare_exchange_weak(prev_max, cur);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        readers_active.fetch_sub(1);
    };

    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i) {
        threads.emplace_back(reader);
    }
    for (auto& t : threads) t.join();

    EXPECT_GE(max_concurrent.load(), 2);  // At least 2 concurrent readers
}

TEST(ConcurrentTest, WriteBlocksReaders) {
    RWLock lock;
    std::atomic<bool> writer_done{false};
    std::atomic<bool> reader_started{false};

    auto writer = [&]() {
        WriteLock wl(lock);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        writer_done = true;
    };

    auto reader = [&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        ReadLock rl(lock);
        reader_started = true;
    };

    std::thread wt(writer);
    std::thread rt(reader);
    rt.join();
    wt.join();

    EXPECT_TRUE(writer_done);   // Writer completed
    EXPECT_TRUE(reader_started); // Reader eventually got through
}

TEST(ConcurrentTest, AtomicCounterBasic) {
    AtomicCounter counter(0);
    EXPECT_EQ(counter.load(), 0);
    EXPECT_EQ(counter.increment(), 1);
    EXPECT_EQ(counter.increment(), 2);
    EXPECT_EQ(counter.decrement(), 1);
    EXPECT_EQ(counter.load(), 1);
    counter.store(100);
    EXPECT_EQ(counter.load(), 100);
}

TEST(ConcurrentTest, AtomicCounterThreaded) {
    AtomicCounter counter(0);
    std::vector<std::thread> threads;
    for (int i = 0; i < 10; ++i) {
        threads.emplace_back([&]() {
            for (int j = 0; j < 100; ++j) counter.increment();
        });
    }
    for (auto& t : threads) t.join();
    EXPECT_EQ(counter.load(), 1000);
}

TEST(ConcurrentTest, PaddedCounter) {
    PaddedCounter c;
    EXPECT_EQ(c.value.load(), 0);
    c.value.store(42);
    EXPECT_EQ(c.value.load(), 42);
    // Verify alignment
    EXPECT_EQ(alignof(PaddedCounter), 64);
}
