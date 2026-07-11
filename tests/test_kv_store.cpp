//
// Created by cw on 2026/7/7.
//
#include "common/kv_store.h"
#include <cassert>
#include<iostream>
int main() {
        kv_store kv_store;
        kv_store.Put("name","1");
        auto st=kv_store.Get("name");
        assert(*st=="1");
        std::cout<<"kv_store tests passed!"<<std::endl;
        return 0;
//         不能直接用 std::string 接收，因为函数返回的是 std::optional<std::string>，而 std::string 是它的“值类型”，两者类型不匹配，编译器会报错。
//
// 但你可以通过以下几种方式来“拿到”里面的字符串（如果存在的话）：
//
// 1. 最安全的方式（推荐）：用 auto 接收，再判断
// cpp
// auto result = kv_store.Get("some_key");
//         if (result) {                        // 检查是否有值
//                 std::string value = *result;     // 用 * 解引用（或 result.value()）
//                 // 使用 value...
//         } else {
//                 // 键不存在，处理空值情况
//         }
//         2. 提供默认值（避免判断）
//         cpp
//         std::string value = kv_store.Get("some_key").value_or("default_value");
//         如果键不存在，value_or 会返回你指定的默认字符串，这样你总能得到一个确定的 std::string。
//
//         3. 强制获取（不推荐，可能抛异常）
//         cpp
//         std::string value = kv_store.Get("some_key").value(); // 无值时会抛 std::bad_optional_access
//         4. 为什么不能直接赋值？
//         std::optional<T> 和 T 是两种不同的类型，C++ 是强类型语言，不会自动把“可能为空的盒子”变成“纯粹的值”。你必须显式地“打开”这个盒子，并决定空值时的处理逻辑。
}
