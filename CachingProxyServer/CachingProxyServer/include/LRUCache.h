#ifndef LRU_CACHE_H
#define LRU_CACHE_H

#include <string>
#include <list>
#include <unordered_map>
#include <ctime>
#include <mutex>

// A simple thread-safe LRU (Least Recently Used) cache with TTL
// (time-to-live) based expiration.
//
// Internally uses:
//   - a doubly linked list (std::list) to keep track of usage order
//     (front = most recently used, back = least recently used)
//   - a hashmap (std::unordered_map) from key -> iterator into the list
//     for O(1) average lookup
//
// get() and put() are both O(1) average time.

struct CacheEntry {
    std::string key;
    std::string value;
    time_t timestamp; // when this entry was stored
};

class LRUCache {
public:
    // capacity: max number of entries the cache can hold
    // ttlSeconds: how long an entry is considered "fresh" before it expires
    LRUCache(size_t capacity, int ttlSeconds)
        : capacity_(capacity), ttlSeconds_(ttlSeconds) {}

    // Returns true and fills 'outValue' if a fresh cached entry exists.
    // Returns false if there is a miss OR the entry has expired.
    bool get(const std::string& key, std::string& outValue) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = lookup_.find(key);
        if (it == lookup_.end()) {
            return false; // cache miss
        }

        // Check freshness (TTL)
        time_t now = time(nullptr);
        if (now - it->second->timestamp > ttlSeconds_) {
            // Entry is stale - remove it and treat as a miss
            items_.erase(it->second);
            lookup_.erase(it);
            return false;
        }

        // Move this entry to the front (most recently used)
        items_.splice(items_.begin(), items_, it->second);
        outValue = it->second->value;
        return true;
    }

    // Insert or update a cache entry. Evicts the least recently used
    // entry if the cache is over capacity.
    void put(const std::string& key, const std::string& value) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = lookup_.find(key);
        if (it != lookup_.end()) {
            // Key already exists - update value/timestamp and move to front
            it->second->value = value;
            it->second->timestamp = time(nullptr);
            items_.splice(items_.begin(), items_, it->second);
            return;
        }

        // Insert new entry at the front
        items_.push_front(CacheEntry{key, value, time(nullptr)});
        lookup_[key] = items_.begin();

        // Evict least recently used entry if over capacity
        if (items_.size() > capacity_) {
            auto last = items_.end();
            --last;
            lookup_.erase(last->key);
            items_.pop_back();
        }
    }

    size_t size() {
        std::lock_guard<std::mutex> lock(mutex_);
        return items_.size();
    }

private:
    size_t capacity_;
    int ttlSeconds_;
    std::list<CacheEntry> items_; // front = most recently used
    std::unordered_map<std::string, std::list<CacheEntry>::iterator> lookup_;
    std::mutex mutex_;
};

#endif // LRU_CACHE_H
