#include "lru_cache.h"
#include <chrono>

LRUCache::LRUCache(int capacity) : capacity_(capacity) {
    head_ = new CacheNode("", "", 0);
    tail_ = new CacheNode("", "", 0);
    head_->next = tail_;
    tail_->prev = head_;
}

LRUCache::~LRUCache() {
    std::lock_guard<std::mutex> lock(mtx_);
    CacheNode* curr = head_;
    while (curr != nullptr) {
        CacheNode* next = curr->next;
        delete curr;
        curr = next;
    }
}

long long LRUCache::getCurrentTime() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

void LRUCache::removeNode(CacheNode* node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
}

void LRUCache::addToHead(CacheNode* node) {
    node->prev = head_;
    node->next = head_->next;
    head_->next->prev = node;
    head_->next = node;
}

void LRUCache::moveToHead(CacheNode* node) {
    removeNode(node);
    addToHead(node);
}

CacheNode* LRUCache::removeTail() {
    CacheNode* node = tail_->prev;
    removeNode(node);
    return node;
}

std::string LRUCache::get(std::string key) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (map_.find(key) == map_.end()) return "";

    CacheNode* node = map_[key];
    // 惰性删除：如果过期了，立刻删掉
    if (node->expireTime > 0 && node->expireTime < getCurrentTime()) {
        removeNode(node);
        map_.erase(key);
        delete node;
        return "";
    }

    moveToHead(node); // 没过期，刷新活跃度
    return node->value;
}

void LRUCache::put(std::string key, std::string value, long long ttl) {
    std::lock_guard<std::mutex> lock(mtx_);
    long long expireTime = (ttl == 0) ? 0 : getCurrentTime() + ttl;

    if (map_.find(key) != map_.end()) {
        CacheNode* node = map_[key];
        node->value = value;
        node->expireTime = expireTime;
        moveToHead(node);
    } else {
        CacheNode* newNode = new CacheNode(key, value, expireTime);
        map_[key] = newNode;
        addToHead(newNode);

        // 超出容量，淘汰尾部
        if (map_.size() > capacity_) {
            CacheNode* tailNode = removeTail();
            map_.erase(tailNode->key);
            delete tailNode;
        }
    }
}

// 主动清理过期数据
void LRUCache::cleanUp() {
    std::lock_guard<std::mutex> lock(mtx_);
    long long now = getCurrentTime();
    
    // 遍历哈希表，清理过期节点 (注意迭代器的正确删除方式)
    for (auto it = map_.begin(); it != map_.end(); ) {
        CacheNode* node = it->second;
        if (node->expireTime > 0 && node->expireTime < now) {
            removeNode(node);
            delete node;
            it = map_.erase(it); // erase 会返回下一个有效的迭代器
        } else {
            ++it;
        }
    }
}