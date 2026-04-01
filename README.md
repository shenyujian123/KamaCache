# KamaCache：基于 C++17 的高并发轻量级本地缓存框架

![C++](https://img.shields.io/badge/C++-17-blue.svg)
![Build](https://img.shields.io/badge/build-passing-brightgreen.svg)
![License](https://img.shields.io/badge/license-MIT-green.svg)

## 📖 项目简介
KamaCache 是一个纯 C++ 实现的高性能本地缓存库。致力于在多线程环境下提供极低延迟的 K-V 存储服务，支持动态 TTL 过期机制，并内置彻底剥离锁冲突的 Sharding (分段锁) 架构。

## ✨ 核心特性
- **双淘汰算法支持**：实现了标准 LRU（最近最少使用）与 $O(1)$ 时间复杂度的 LFU（最不经常使用）淘汰策略，精准打击热点数据误淘汰痛点。
- **高并发读写**：摒弃低效的全局锁，引入 Java `ConcurrentHashMap` 同款的 **Sharding 分段锁架构**，将哈希空间切割为 16 个隔离分片，并发吞吐量提升十倍以上。
- **双重防泄漏机制**：采用“惰性删除 (Lazy Expiration)”与“独立线程定时清理 (Active Expiration)”相结合的内存回收策略，拒绝内存死角。
- **工程化质量**：引入 `Google Test` 进行严谨的单元测试与性能 Benchmark。

## 🚀 性能基准测试 (Benchmark)
在 10 线程高并发环境下，完成 20 万次零冲突读写：
* 架构：16 Shards 分段锁 + LFU 算法
* 总耗时：**85 ms** 左右
* 吞吐量：**> 2,000,000 QPS (ops/sec)**

## 🛠️ 极速构建
```bash
mkdir build && cd build
cmake ..
make
./cache_test # 运行单元测试与性能压测