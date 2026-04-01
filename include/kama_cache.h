#pragma once
#include "cache_policy.h"
#include <thread>
#include <atomic>
#include <condition_variable>
#include <vector>
#include <functional> // 为了使用 std::hash

class KamaCache {
private:
    static const int NUM_SHARDS = 16;              // 分片数量 (通常是 2 的 n 次方)
    std::vector<CachePolicy*> shards_;             // 存储 16 个底层缓存实例
    
    std::thread clean_thread_;                     // 后台清理线程
    std::atomic<bool> is_running_;                 
    std::mutex cv_mtx_;
    std::condition_variable cv_;                   

    void backgroundCleanTask();                    
    
    // 核心函数：根据 Key 计算应该去哪个分片
    size_t getShardIndex(const std::string& key) const {
        std::hash<std::string> hash_fn;
        return hash_fn(key) % NUM_SHARDS;
    }

public:
    KamaCache(int capacity, int policy_type = 0);
    ~KamaCache();

    void put(std::string key, std::string value, long long ttl_ms = 0);
    std::string get(std::string key);
};