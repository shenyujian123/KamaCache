#pragma once
#include <string>

// 双向链表节点
struct CacheNode {
    std::string key;
    std::string value;
    long long expireTime; 
    int freq;             // 【新增】访问频次
    CacheNode* prev;
    CacheNode* next;

    CacheNode(std::string k, std::string v, long long expire)
        // 新节点创建时，频次默认为 1
        : key(k), value(v), expireTime(expire), freq(1), prev(nullptr), next(nullptr) {}
};