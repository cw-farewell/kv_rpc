//
// LRU Cache 单元测试
//
#include "common/lru_cache.h"
#include <cassert>
#include <iostream>

int main() {
    // ─── 测试1：基本 Put / Get ───
    {
        LRUCache cache(3);
        cache.Put("a", "1");
        cache.Put("b", "2");
        cache.Put("c", "3");

        assert(*cache.Get("a") == "1");
        assert(*cache.Get("b") == "2");
        assert(*cache.Get("c") == "3");
        assert(cache.Size() == 3);
        std::cout << "✓ 测试1 通过：基本 Put/Get" << std::endl;
    }

    // ─── 测试2：Get 不存在的 key 返回 nullopt ───
    {
        LRUCache cache(3);
        auto result = cache.Get("not_exist");
        assert(!result.has_value());
        std::cout << "✓ 测试2 通过：不存在的 key 返回 nullopt" << std::endl;
    }

    // ─── 测试3：淘汰机制（核心）───
    {
        LRUCache cache(2);  // 容量只有 2
        cache.Put("a", "1");
        cache.Put("b", "2");
        // 此时 list: [b, a]

        cache.Put("c", "3");  // 超过容量！a 是最久未用的，应该被淘汰
        // 此时 list: [c, b]

        assert(!cache.Get("a").has_value());  // a 被淘汰了
        assert(*cache.Get("b") == "2");       // b 还在
        assert(*cache.Get("c") == "3");       // c 在
        assert(cache.Size() == 2);
        std::cout << "✓ 测试3 通过：容量满时淘汰最久未用" << std::endl;
    }

    // ─── 测试4：访问会改变 LRU 顺序 ───
    {
        LRUCache cache(2);
        cache.Put("a", "1");
        cache.Put("b", "2");
        // list: [b, a]

        cache.Get("a");  // 访问 a，a 移到前面，b 变成最久未用
        // list: [a, b]

        cache.Put("c", "3");  // 淘汰 b
        assert(*cache.Get("a") == "1");       // a 还在
        assert(!cache.Get("b").has_value());  // b 被淘汰
        assert(*cache.Get("c") == "3");
        assert(cache.Size() == 2);
        std::cout << "✓ 测试4 通过：Get 会刷新访问顺序" << std::endl;
    }

    // ─── 测试5：Put 已存在的 key 会更新值并刷新顺序 ───
    {
        LRUCache cache(2);
        cache.Put("a", "1");
        cache.Put("b", "2");
        // list: [b, a]

        cache.Put("a", "NEW");  // 更新 a 的值，a 移到前面
        // list: [a, b]

        assert(*cache.Get("a") == "NEW");
        assert(cache.Size() == 2);  // 数量没变

        cache.Put("c", "3");  // 淘汰 b
        assert(*cache.Get("a") == "NEW");
        assert(!cache.Get("b").has_value());
        std::cout << "✓ 测试5 通过：更新已存在的 key 不增加数量但刷新顺序" << std::endl;
    }

    // ─── 测试6：Delete ───
    {
        LRUCache cache(3);
        cache.Put("a", "1");
        cache.Put("b", "2");

        assert(cache.Delete("a") == true);
        assert(cache.Delete("a") == false);  // 重复删返回 false
        assert(!cache.Get("a").has_value());
        assert(cache.Size() == 1);
        std::cout << "✓ 测试6 通过：Delete 功能" << std::endl;
    }

    // ─── 测试7：Clear ───
    {
        LRUCache cache(3);
        cache.Put("a", "1");
        cache.Put("b", "2");
        cache.Clear();
        assert(cache.Size() == 0);
        assert(!cache.Get("a").has_value());
        std::cout << "✓ 测试7 通过：Clear 清空" << std::endl;
    }

    // ─── 测试8：空值也能存 ───
    {
        LRUCache cache(2);
        cache.Put("key", "");  // 存空字符串
        auto result = cache.Get("key");
        assert(result.has_value());  // key 存在
        assert(*result == "");       // 值是空的
        std::cout << "✓ 测试8 通过：空值也能正确存取" << std::endl;
    }

    std::cout << "\n========== 全部测试通过！ ==========" << std::endl;
    return 0;
}
