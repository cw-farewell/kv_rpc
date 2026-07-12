//
// Created by cw on 2026/7/7.
//

#ifndef KV_RPC_KV_STORE_H
#define KV_RPC_KV_STORE_H


#include <unordered_map>
#include <shared_mutex>
#include <mutex>
#include <optional>
#include <string>

class kv_store {
    std::unordered_map<std::string,std::string> data_;
    mutable std::shared_mutex mtx_;//mutable允许在const方法里加锁
public:
    void Put(const std::string& key,const std::string& value) {
        std::unique_lock lock(mtx_);//写锁，独占
        data_[key]=value;
    }
    std::optional<std::string> Get(const std::string &key) {
        std::shared_lock lock(mtx_);//读锁，共享
        auto it=data_.find(key);
        if (it!=data_.end())return it->second;
        return std::nullopt;
    }
    bool Delete(const std::string& key) {
        std::unique_lock lock(mtx_);
        return data_.erase(key)>0;
    }
    size_t Size() {
        std::shared_lock lock(mtx_);
        return data_.size();
    }
};
#endif //KV_RPC_KV_STORE_H
