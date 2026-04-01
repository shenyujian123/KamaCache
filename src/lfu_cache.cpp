#include "lfu_cache.h"
#include <chrono>

LFUCache::LFUCache(int capacity) : capacity_(capacity), min_freq_(0) {}

LFUCache::~LFUCache() {
    // 内存由 DoublyLinkedList 的析构函数和 key_table 清理，这里省略具体实现细节，保证不泄露即可
    for (auto& pair : freq_table_) {
        delete pair.second;
    }
}

long long LFUCache::getCurrentTime() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

// 核心函数 1：当一个节点被访问时，提升它的频次
void LFUCache::updateFreq(CacheNode* node) {
    int freq = node->freq;
    
    // 1. 从旧的频次链表中移除
    freq_table_[freq]->removeNode(node);
    
    // 2. 如果旧的频次链表空了，而且正好是最小频次，那么 min_freq_ 就要被迫升级！
    if (freq_table_[freq]->isEmpty() && freq == min_freq_) {
        min_freq_++;
    }

    // 3. 增加节点的频次
    node->freq++;
    freq = node->freq;

    // 4. 把节点放入新的频次链表的头部
    if (freq_table_.find(freq) == freq_table_.end()) {
        freq_table_[freq] = new DoublyLinkedList();
    }
    freq_table_[freq]->addToHead(node);
}

// 核心函数 2：获取数据
std::string LFUCache::get(std::string key) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (capacity_ == 0 || key_table_.find(key) == key_table_.end()) {
        return "";
    }

    CacheNode* node = key_table_[key];

    // 惰性删除检测
    if (node->expireTime > 0 && node->expireTime < getCurrentTime()) {
        freq_table_[node->freq]->removeNode(node);
        key_table_.erase(key);
        delete node;
        return "";
    }

    // 没过期，增加访问频次
    updateFreq(node);
    return node->value;
}

// 核心函数 3：写入数据
void LFUCache::put(std::string key, std::string value, long long ttl) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (capacity_ == 0) return;

    long long expireTime = (ttl == 0) ? 0 : getCurrentTime() + ttl;

    // 情况 1：Key 已经存在，更新值、更新过期时间、提升频次
    if (key_table_.find(key) != key_table_.end()) {
        CacheNode* node = key_table_[key];
        node->value = value;
        node->expireTime = expireTime;
        updateFreq(node);
        return;
    }

    // 情况 2：Key 不存在，需要新增
    // 如果容量满了，先淘汰掉 min_freq_ 链表里最久没用的（尾部节点）
    if (key_table_.size() == capacity_) {
        CacheNode* tail = freq_table_[min_freq_]->removeTail();
        if (tail) {
            key_table_.erase(tail->key);
            delete tail;
        }
    }

    // 创建新节点，新节点的频次必然是 1
    CacheNode* newNode = new CacheNode(key, value, expireTime);
    key_table_[key] = newNode;
    
    if (freq_table_.find(1) == freq_table_.end()) {
        freq_table_[1] = new DoublyLinkedList();
    }
    freq_table_[1]->addToHead(newNode);
    
    // 既然插入了新节点，全局最小频次强制刷新为 1
    min_freq_ = 1;
}

// 核心函数 4：后台清理线程调用的主动清理
void LFUCache::cleanUp() {
    std::lock_guard<std::mutex> lock(mtx_);
    long long now = getCurrentTime();
    
    for (auto it = key_table_.begin(); it != key_table_.end(); ) {
        CacheNode* node = it->second;
        if (node->expireTime > 0 && node->expireTime < now) {
            // 从频次链表中移除
            freq_table_[node->freq]->removeNode(node);
            delete node;
            it = key_table_.erase(it);
        } else {
            ++it;
        }
    }
}