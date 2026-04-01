#include "kama_cache.h"
#include "lru_cache.h"
#include "lfu_cache.h"
#include <algorithm>

KamaCache::KamaCache(int capacity, int policy_type) {
    // 将总容量平摊给 16 个分片 (保证每个分片至少容量为1)
    int capacity_per_shard = std::max(1, capacity / NUM_SHARDS);

    for (int i = 0; i < NUM_SHARDS; ++i) {
        if (policy_type == 0) {
            shards_.push_back(new LRUCache(capacity_per_shard));
        } else if (policy_type == 1) {
            shards_.push_back(new LFUCache(capacity_per_shard));
        }
    }
    
    is_running_ = true;
    clean_thread_ = std::thread(&KamaCache::backgroundCleanTask, this);
}

KamaCache::~KamaCache() {
    is_running_ = false;
    cv_.notify_one(); 
    
    if (clean_thread_.joinable()) {
        clean_thread_.join();
    }
    
    // 释放 16 个分片的内存
    for (auto shard : shards_) {
        delete shard;
    }
}

void KamaCache::put(std::string key, std::string value, long long ttl_ms) {
    size_t index = getShardIndex(key);  // 计算落在哪个桶
    shards_[index]->put(key, value, ttl_ms); // 路由过去
}

std::string KamaCache::get(std::string key) {
    size_t index = getShardIndex(key);
    return shards_[index]->get(key);
}

void KamaCache::backgroundCleanTask() {
    while (is_running_) {
        std::unique_lock<std::mutex> lock(cv_mtx_);
        if (cv_.wait_for(lock, std::chrono::seconds(2), [this] { return !is_running_.load(); })) {
            break; 
        }
        
        // 后台线程遍历 16 个分片，挨个执行清理
        for (auto shard : shards_) {
            shard->cleanUp();
        }
    }
}