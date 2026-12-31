#include <gtest/gtest.h>
#include <thread>
#include <vector>
#include <string>
#include "../include/cache.hpp"
TEST(CacheConcurrencyTest, ConcurrentExpirationAndClear) {
    Cache cache(20);
    std::vector<std::thread> workers;

    for (int t = 0; t < 6; ++t) {
        workers.emplace_back([&cache, t]() {
            for (int i = 0; i < 2000; ++i) {
                std::string key = "ttl_key_" + std::to_string(i % 15);
                if (i % 5 == 0) {
                    // Insert already-expired entry (timestamp = 1) to trigger lazy deletion in get()
                    cache.putValue(key, "stale", 1);
                } else if (i % 5 == 1) {
                    cache.putValue(key, "fresh");
                } else {
                    cache.getValue(key);
                }
            }
        });
    }

    for (auto& w : workers) {
        w.join();
    }

    cache.putValue("ok", "1");
    EXPECT_EQ(cache.getValue("ok"), "1");
}


TEST(CacheConcurrencyTest, ConcurrentPutAndGetNoCrashOrCorruption) {
    const size_t capacity = 50;
    Cache cache(capacity);

    const int num_threads = 8;
    const int ops_per_thread = 5000;
    std::vector<std::thread> workers;

    for (int t = 0; t < num_threads; ++t) {
        workers.emplace_back([&cache, t, ops_per_thread]() {
            for (int i = 0; i < ops_per_thread; ++i) {
                // Intentionally overlapping keys (0..99) to force evictions & updates
                std::string key = "key_" + std::to_string((t * 17 + i) % 100);
                std::string val = "val_" + std::to_string(t) + "_" + std::to_string(i);

                if (i % 2 == 0) {
                    cache.putValue(key, val);
                } else {
                    std::string res = cache.getValue(key);
                    EXPECT_FALSE(res.empty());
                }
            }
        });
    }

    for (auto& w : workers) {
        w.join();
    }

    // Verify cache remains usable and consistent after heavy contention
    cache.putValue("final_key", "final_val");
    EXPECT_EQ(cache.getValue("final_key"), "final_val");
}


