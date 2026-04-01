cmake_minimum_required(VERSION 3.14)
project(KamaCacheProj)

# 开启 C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 头文件路径
include_directories(${PROJECT_SOURCE_DIR}/include)

# 编译核心库
file(GLOB CACHE_SOURCES "src/*.cpp")
add_library(cache_lib STATIC ${CACHE_SOURCES})

# 编译你之前的普通测试程序
add_executable(main example/main.cpp)
target_link_libraries(main PRIVATE cache_lib pthread)

# ========================================================
# 终极方案：直接寻找本地的 GTest (不需要联网下载！)
# ========================================================
find_package(GTest REQUIRED)
enable_testing()

# 编译单元测试程序
add_executable(cache_test tests/test_cache.cpp)

# 链接缓存库、本地 GTest 库、多线程库
target_link_libraries(cache_test PRIVATE cache_lib GTest::gtest_main pthread)

# 注册测试
add_test(NAME MyCacheTests COMMAND cache_test)