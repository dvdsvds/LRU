#pragma once

#include <list>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <iostream>
#include <chrono>

template<typename K, typename V>
class LRU {
    public:
        struct Stats {
            size_t hits = 0;
            size_t misses = 0;
            size_t evictions = 0;
        };
    private:
        struct Entry {
            K key;
            V value;
            std::chrono::steady_clock::time_point expire_time;
        };
        using ListIt = typename std::list<Entry>::iterator;
        size_t capacity;
        std::list<Entry> lst;
        std::unordered_map<K, ListIt> hash;
        Stats stats_;

        std::chrono::milliseconds default_ttl = std::chrono::milliseconds::zero();
        mutable std::mutex mu_;

    public:
        LRU(size_t capacity) : capacity(capacity) {}
        std::optional<V> get(const K& key);
        void put(const K& key, const V& value, std::chrono::milliseconds ttl = std::chrono::milliseconds::zero());

        size_t size() const;
        bool empty() const;
        bool erase(const K& key);
        void clear();

        void print() const;
        Stats stats() const;

        void set_ttl(std::chrono::milliseconds ttl);
};

template<typename K, typename V>
void LRU<K, V>::set_ttl(std::chrono::milliseconds ttl) {
    std::lock_guard<std::mutex> lock(mu_);
    default_ttl = ttl;
}

template<typename K, typename V>
typename LRU<K, V>::Stats LRU<K, V>::stats() const {
    std::lock_guard<std::mutex> lock(mu_);
    return stats_;
}

template<typename K, typename V>
size_t LRU<K, V>::size() const {
    std::lock_guard<std::mutex> lock(mu_);
    return hash.size();
}

template<typename K, typename V>
bool LRU<K, V>::empty() const {
    std::lock_guard<std::mutex> lock(mu_);
    return hash.empty();
}

template<typename K, typename V>
bool LRU<K, V>::erase(const K& key) {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = hash.find(key);

    // hash에 key가 있을 때
    if (it != hash.end()) {
        lst.erase(it->second);
        hash.erase(it);
        return true;
    }
    return false;
}

template<typename K, typename V>
void LRU<K, V>::clear() {
    std::lock_guard<std::mutex> lock(mu_);
    lst.clear();
    hash.clear();
}

template<typename K, typename V>
std::optional<V> LRU<K, V>::get(const K& key) {
    std::lock_guard<std::mutex> lock(mu_);
    // hash에서 노드 iterator 얻기
    auto it = hash.find(key);
    // splice로 그 노드 맨 뒤로 이동
    if (it == hash.end()) {
        // key가 없는 경우
        stats_.misses++;
        return std::nullopt;
    }     
    // key가 있는 경우
    if(it->second->expire_time < std::chrono::steady_clock::now()) {
        // 만료됐을 때
        lst.erase(it->second);
        hash.erase(it);
        stats_.misses++;
        return std::nullopt;
    } else {
        // 만료되지 않았을 때
        lst.splice(lst.end(), lst, it->second);
        stats_.hits++;
        // value 반환
        return it->second->value;

    }
}

template<typename K, typename V>
void LRU<K, V>::put(const K& key, const V& value, std::chrono::milliseconds ttl) {
    std::lock_guard<std::mutex> lock(mu_);
    Entry entry;
    // ttl이 0이 아닐 때(사용)
    auto now = std::chrono::steady_clock::now();
    if (ttl != std::chrono::milliseconds::zero()) {
        entry.expire_time = now + ttl;  
    } else if ((ttl == std::chrono::milliseconds::zero()) && (default_ttl != std::chrono::milliseconds::zero())) {
        entry.expire_time = now + default_ttl;
    } else {
        entry.expire_time = std::chrono::steady_clock::time_point::max();
    }

    auto it = hash.find(key);
    // hash에 key가 이미 있을 때
    if (it != hash.end()) {
        // 노드의 value 갱신
        it->second->value = value;
        it->second->expire_time = entry.expire_time;
        // 노드를 맨 뒤로 이동
        lst.splice(lst.end(), lst, it->second);
    } else {
        // 꽉 찼을 때
        if (hash.size() >= capacity) {
            hash.erase(lst.front().key);
            lst.pop_front();
            stats_.evictions++;
        }
        lst.push_back({key, value, entry.expire_time});
        hash[key] = std::prev(lst.end());
    }
}

template<typename K, typename V>
void LRU<K, V>::print() const {
    std::lock_guard<std::mutex> lock(mu_);
    for(const auto& node : lst) {
        std::cout << "[" << node.key << "," << "\"" << node.value << "\"]";
    }
    std::cout << std::endl;
}
