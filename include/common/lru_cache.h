//
// Created by cw on 2026/7/11.
// LRU Cache — 线程安全、带容量限制的 KV 缓存
//
// 数据结构：双向链表(list) + 哈希表(unordered_map)
//   - list：存 key-value，头部 = 最近使用，尾部 = 最久不用
//   - map：  key → list 迭代器，实现 O(1) 定位
// 读写锁：shared_mutex，读共享、写独占

#ifndef KV_RPC_LRU_CACHE_H
#define KV_RPC_LRU_CACHE_H

#include <list>
#include <unordered_map>
#include <shared_mutex>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

class LRUCache {
    size_t capacity_;

    // 双向链表：pair<key, value>
    // front = 最近访问，back = 最久未访问（淘汰端）
    using KVList = std::list<std::pair<std::string, std::string>>;
    KVList list_;

    // 哈希表：key → list 中的位置
    std::unordered_map<std::string, KVList::iterator> map_;

    mutable std::shared_mutex mtx_;

public:
    explicit LRUCache(size_t capacity = 1000) : capacity_(capacity) {}

    // ── 写入 ──
    void Put(const std::string& key, const std::string& value) {
        std::unique_lock lock(mtx_);  // 写锁：独占

        auto it = map_.find(key);
        if (it != map_.end()) {
            // key 已存在：更新值 + 移到最前面
            it->second->second = value;
            list_.splice(list_.begin(), list_, it->second);
        } else {
            // key 不存在
            if (list_.size() >= capacity_) {
                // 满了：淘汰最后一个（最久未用）
                auto& back = list_.back();
                map_.erase(back.first);
                list_.pop_back();
            }
            // 插到最前面
            list_.emplace_front(key, value);
            map_[key] = list_.begin();
        }
    }

    // ── 读取 ──
    std::optional<std::string> Get(const std::string& key) {
        std::unique_lock lock(mtx_);  // 写锁：因为要调整链表顺序
        // 注：不能用 shared_lock，因为 splice 会修改链表
        // 实际上高并发场景可以用更精细的锁，这里先保持简单

        auto it = map_.find(key);
        if (it == map_.end()) {
            return std::nullopt;
        }
        // 找到了：移到最前面（标记为最近使用）
        list_.splice(list_.begin(), list_, it->second);
        return it->second->second;  // 返回 value
    }

    // ── 删除 ──
    bool Delete(const std::string& key) {
        std::unique_lock lock(mtx_);

        auto it = map_.find(key);
        if (it == map_.end()) {
            return false;
        }
        list_.erase(it->second);
        map_.erase(it);
        return true;
    }

    // ── 大小 ──
    size_t Size() const {
        std::shared_lock lock(mtx_);  // 读锁
        return list_.size();
    }

    // ── 容量 ──
    size_t Capacity() const {
        return capacity_;
    }

    // ── 清空 ──
    void Clear() {
        std::unique_lock lock(mtx_);
        list_.clear();
        map_.clear();
    }
};

#endif //KV_RPC_LRU_CACHE_H
