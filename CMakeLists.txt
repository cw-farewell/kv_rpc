cmake_minimum_required(VERSION 3.14)
project(kv-rpc LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
include_directories(${PROJECT_SOURCE_DIR}/include)

#先编译一个空的main
add_executable(test_main tests/test_main.cpp
)
add_executable(
       test_buffer tests/test_buffer.cpp
)
add_executable(
        test_kv_store tests/test_kv_store.cpp
)
add_executable(
        server src/server.cpp
)
add_executable(
        client src/client.cpp
)
add_executable(
        test_lru_cache tests/test_lru_cache.cpp
)
add_executable(
        test_client tests/test_client.cpp
)
add_executable(
        test_async_client tests/test_async_client.cpp
)
#找到zlib
find_package(ZLIB REQUIRED)
#将两个目标链接上
target_link_libraries(server PRIVATE ZLIB::ZLIB)
target_link_libraries(client PRIVATE ZLIB::ZLIB)
target_link_libraries(test_client PRIVATE ZLIB::ZLIB)
target_link_libraries(server PRIVATE ZLIB::ZLIB pthread)
target_link_libraries(test_async_client PRIVATE ZLIB::ZLIB pthread)