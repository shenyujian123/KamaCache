#pragma once
#include "cache_policy.h"
#include "cache_node.h"
#include <unordered_map>
#include <mutex>

// 独立的双向链表类 (专门给频次哈希表使用)
class DoublyLinkedList {
public:
    CacheNode* head;
    CacheNode* tail;

    DoublyLinkedList() {
        head = new CacheNode("", "", 0);
        tail = new CacheNode("", "", 0);
        head->next = tail;
        tail->prev = head;
    }

    ~DoublyLinkedList() {
        // 析构逻辑，释放所有节点
        CacheNode* curr = head;
        while (curr) {
            CacheNode* next = curr->next;
            delete curr;
            curr = next;
        }
    }

    void addToHead(CacheNode* node) {
        node->prev = head;
        node->next = head->next;
        head->next->prev = node;
        head->next = node;
    }

    void removeNode(CacheNode* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

    CacheNode* removeTail() {
        if (isEmpty()) return nullptr;
        CacheNode* node = tail->prev;
        removeNode(node);
        return node;
    }

    bool isEmpty() const {
        return head->next == tail;
    }
};

// LFU 缓存类实现
class LFUCache : public CachePolicy {
private:
    int capacity_;
    int min_freq_; // 当前最小频次
    std::mutex mtx_;

    // key -> 节点
    std::unordered_map<std::string, CacheNode*> key_table_;
    // freq -> 双向链表
    std::unordered_map<int, DoublyLinkedList*> freq_table_;

    long long getCurrentTime() const;
    void updateFreq(CacheNode* node); // 核心操作：增加频次

public:
    explicit LFUCache(int capacity);
    ~LFUCache() override;

    void put(std::string key, std::string value, long long ttl) override;
    std::string get(std::string key) override;
    void cleanUp() override;
};