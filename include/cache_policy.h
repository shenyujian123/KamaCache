#pragma once
#include <string>

// 缓存淘汰策略基类
class CachePolicy {
public:
    virtual ~CachePolicy() = default;
    
    // 写入数据
    virtual void put(std::string key, std::string value, long long ttl) = 0;
    
    // 读取数据
    virtual std::string get(std::string key) = 0;
    
    // 主动清理过期数据 (供后台线程调用)
    virtual void cleanUp() = 0; 
};