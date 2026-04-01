#include "kama_cache.h"
#include <iostream>

int main() {
    std::cout << "=== 初始化 KamaCache (使用 LFU 策略，容量=3) ===\n";
    // 第二个参数传 1，代表使用 LFU
    KamaCache cache(3, 1); 

    cache.put("A", "Data_A"); // 频次1
    cache.put("B", "Data_B"); // 频次1
    cache.put("C", "Data_C"); // 频次1
    
    std::cout << "\n[连续访问 A 和 B]\n";
    cache.get("A"); // A 频次变成 2
    cache.get("A"); // A 频次变成 3
    cache.get("B"); // B 频次变成 2
    
    std::cout << "\n[此时插入新数据 D，触发淘汰]\n";
    cache.put("D", "Data_D"); 
    // 此时容量超了，C 的频次是1（最小），所以虽然最后插入的是C，但被淘汰的依然是 C！
    
    std::cout << "获取 A: " << (cache.get("A").empty() ? "被淘汰" : "存在") << "\n";
    std::cout << "获取 B: " << (cache.get("B").empty() ? "被淘汰" : "存在") << "\n";
    std::cout << "获取 C: " << (cache.get("C").empty() ? "被淘汰(符合预期!)" : "存在(报错!)") << "\n";
    std::cout << "获取 D: " << (cache.get("D").empty() ? "被淘汰" : "存在") << "\n";

    return 0;
}