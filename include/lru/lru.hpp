#pragma once

#include <list>
#include <optional>
#include <unordered_map>
#include <utility>
#include <iostream>

struct Stats {
}
template<typename K, typename V>
class LRU {
    private:
        using ListIt = typename std::list<std::pair<K, V>>::iterator;
        size_t capacity;
        std::list<std::pair<K, V>> lst;
        std::unordered_map<K, ListIt> hash;
    public:
        LRU(size_t capacity) : capacity(capacity) {}
        std::optional<V> get(const K& key);
        void put(const K& key, const V& value);

        size_t size() const;
        bool empty() const;
        bool erase(const K& key);
        void clear();

        void print() const;
};

template<typename K, typename V>
size_t LRU<K, V>::size() const {
    return hash.size();
}

template<typename K, typename V>
bool LRU<K, V>::empty() const {
    return hash.empty();
}

template<typename K, typename V>
bool LRU<K, V>::erase(const K& key) {
    auto it = hash.find(key);

    // hash에 key가 있을 때
    if(it != hash.end()) {
        lst.erase(it->second);
        hash.erase(it);
        return true;
    }
    return false;
}

template<typename K, typename V>
void LRU<K, V>::clear() {
    lst.clear();
    hash.clear();
}

template<typename K, typename V>
std::optional<V> LRU<K, V>::get(const K& key) {
    // hash에서 노드 iterator 얻기
    auto it = hash.find(key);
    // splice로 그 노드 맨 뒤로 이동
    if(it == hash.end()) {
        // key가 없는 경우
        return std::nullopt;
    }     
    // key가 있는 경우
    lst.splice(lst.end(), lst, it->second);
    // value 반환
    return it->second->second;
}

template<typename K, typename V>
void LRU<K, V>::put(const K& key, const V& value) {
    auto it = hash.find(key);
    // hash에 key가 이미 있을 때
    if(it != hash.end()) {
        // 노드의 value 갱신
        it->second->second = value;
        // 노드를 맨 뒤로 이동
        lst.splice(lst.end(), lst, it->second);
    } else {
        // 꽉 찼을 때
        if(hash.size() >= capacity) {
            hash.erase(lst.front().first);
            lst.pop_front();
        }
        lst.push_back({key, value});
        hash[key] = std::prev(lst.end());
    }
}

template<typename K, typename V>
void LRU<K, V>::print() const {
    for(const auto& node : lst) {
        std::cout << "[" << node.first << "," << "\"" << node.second << "\"]";
    }
    std::cout << std::endl;
}
