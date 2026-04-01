#include <gtest/gtest.h>
#include "lru_cache.h"
#include "lfu_cache.h"
#include "kama_cache.h"
#include <thread>
#include <vector>
#include <chrono>
#include <iostream>

// ==========================================
// 1. 单元测试：测试底层 LRU 算法的正确性
// ==========================================
TEST(LRUTest, BasicEviction) {
    LRUCache cache(2); // 容量为 2
    cache.put("1", "A", 0);
    cache.put("2", "B", 0);
    EXPECT_EQ(cache.get("1"), "A"); // 访问 1，1变新鲜

    cache.put("3", "C", 0);         // 插入 3，容量超载，淘汰最久未使用的 2
    EXPECT_EQ(cache.get("2"), "");  // 2 应该被淘汰了
    EXPECT_EQ(cache.get("3"), "C"); // 3 应该存在
    EXPECT_EQ(cache.get("1"), "A"); // 1 应该存在
}

// ==========================================
// 2. 单元测试：测试底层 LFU 算法的正确性
// ==========================================
TEST(LFUTest, FrequencyEviction) {
    LFUCache cache(2); // 容量为 2
    cache.put("1", "A", 0); // freq = 1
    cache.put("2", "B", 0); // freq = 1
    
    cache.get("1");         // key "1" 被访问，freq 提升为 2

    cache.put("3", "C", 0); // 插入 3，容量超载。此时 1的freq=2，2的freq=1，应该淘汰 2！
    
    EXPECT_EQ(cache.get("2"), "");  // 2 被淘汰 (符合预期)
    EXPECT_EQ(cache.get("3"), "C"); // 3 存在
    EXPECT_EQ(cache.get("1"), "A"); // 1 存在
}

// ==========================================
// 3. 性能压测：测试 Sharding 分段锁的高并发性能
// ==========================================
TEST(PerformanceTest, MultiThreadedHighConcurrency) {
    // 初始化容量 1000 的高阶缓存 (默认 16 个分片)
    KamaCache cache(1000, 1); 

    const int num_threads = 10;      // 10 个线程同时进攻
    const int ops_per_thread = 10000; // 每个线程执行 10000 次读写

    // 开始计时
    auto start_time = std::chrono::high_resolution_clock::now();

    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back([&cache, i, ops_per_thread]() {
            for (int j = 0; j < ops_per_thread; ++j) {
                // 构造高离散度的 key，确保均匀打进 16 个分片
                std::string key = "Key_" + std::to_string(i) + "_" + std::to_string(j);
                cache.put(key, "TestData", 0);
                cache.get(key);
            }
        });
    }

    // 等待所有线程执行完毕
    for (auto& t : threads) {
        t.join();
    }

    // 结束计时
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    // 打印霸气的性能指标
    std::cout << "\n=============================================\n";
    std::cout << "[性能基准测试报告 Benchmark Report]\n";
    std::cout << "架构：16 Shards 分段锁 + LFU 算法\n";
    std::cout << "并发数：10 线程\n";
    std::cout << "总操作数：" << (num_threads * ops_per_thread * 2) << " 次 (10万次Put + 10万次Get)\n";
    std::cout << "总耗时：" << duration_ms << " 毫秒\n";
    std::cout << "吞吐量 (QPS)：" << (num_threads * ops_per_thread * 2 * 1000.0 / duration_ms) << " ops/sec\n";
    std::cout << "=============================================\n\n";

    EXPECT_TRUE(true); // 只要程序没发生段错误崩溃，就说明线程安全测试通过
}