#pragma once
#include "cache_policy.h"
#include "cache_node.h"
#include <unordered_map>
#include <mutex>

class LRUCache : public CachePolicy {
private:
    int capacity_;
    std::unordered_map<std::string, CacheNode*> map_;
    CacheNode* head_;
    CacheNode* tail_;
    std::mutex mtx_; // 保证线程安全

    void moveToHead(CacheNode* node);
    void removeNode(CacheNode* node);
    void addToHead(CacheNode* node);
    CacheNode* removeTail();
    long long getCurrentTime() const;

public:
    explicit LRUCache(int capacity);
    ~LRUCache() override;

    void put(std::string key, std::string value, long long ttl) override;
    std::string get(std::string key) override;
    void cleanUp() override;
};