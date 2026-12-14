/*
    ConcurrentHashMap C++ Library
    A thread-safe hash map implementation in C++ with support for concurrent read and write operations.
    This C++ library provides a ConcurrentHashMap class that allows multiple threads to perform read and write operations on a hash map concurrently. It uses std::shared_mutex per bucket to provide efficient and safe concurrent access, with std::list within each bucket to handle collisions.
    Author               : Eray Ozturk | erayozturk1@gmail.com
    URL                  : github.com/diffstorm
    Date                 : 12/09/2020
*/

#ifndef CONCURRENT_HASH_MAP_H
#define CONCURRENT_HASH_MAP_H

#include <algorithm>
#include <atomic>
#include <functional>
#include <iostream>
#include <list>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <utility>
#include <vector>

template <typename Key, typename Value, typename Hash = std::hash<Key>>
class ConcurrentHashMap
{
private:
    struct Node
    {
        Key key;
        Value value;
    };

    std::vector<std::list<Node>> buckets;
    mutable std::vector<std::shared_mutex> mutexes;
    Hash hashFunction;
    std::atomic<std::size_t> elementCount{0};

    std::size_t bucketIndex(const Key &key) const
    {
        return hashFunction(key) % buckets.size();
    }

public:
    explicit ConcurrentHashMap(std::size_t num_buckets = 16)
        : buckets(std::max<std::size_t>(1, num_buckets)),
          mutexes(std::max<std::size_t>(1, num_buckets)) {}

    ConcurrentHashMap(const ConcurrentHashMap &) = delete;
    ConcurrentHashMap &operator=(const ConcurrentHashMap &) = delete;
    ~ConcurrentHashMap() = default;

    // Insert or update a key-value pair in the hash map
    void insert(const Key &key, Value value)
    {
        std::size_t index = bucketIndex(key);
        std::unique_lock lock(mutexes[index]);
        auto &bucket = buckets[index];
        auto it = std::find_if(bucket.begin(), bucket.end(),
                               [&](const Node &node)
        {
            return node.key == key;
        });

        if(it != bucket.end())
        {
            it->value = std::move(value);
        }
        else
        {
            bucket.push_back(Node{key, std::move(value)});
            elementCount.fetch_add(1, std::memory_order_release);
        }
    }

    // Retrieve the value associated with a key from the hash map
    std::optional<Value> get(const Key &key) const
    {
        std::size_t index = bucketIndex(key);
        std::shared_lock lock(mutexes[index]);
        const auto &bucket = buckets[index];
        auto it = std::find_if(bucket.begin(), bucket.end(),
                               [&](const Node &node)
        {
            return node.key == key;
        });
        return (it != bucket.end()) ? std::optional<Value>(it->value) : std::nullopt;
    }

    // Find the value associated with a key (thread-safe value-returning lookup)
    std::optional<Value> find(const Key &key) const
    {
        return get(key);
    }

    // Check whether a key exists in the hash map
    bool contains(const Key &key) const
    {
        std::size_t index = bucketIndex(key);
        std::shared_lock lock(mutexes[index]);
        const auto &bucket = buckets[index];
        return std::any_of(bucket.begin(), bucket.end(),
                           [&](const Node &node)
        {
            return node.key == key;
        });
    }

    // Remove a key-value pair from the hash map; returns true if removed
    bool remove(const Key &key)
    {
        std::size_t index = bucketIndex(key);
        std::unique_lock lock(mutexes[index]);
        auto &bucket = buckets[index];
        auto it = std::find_if(bucket.begin(), bucket.end(),
                               [&](const Node &node)
        {
            return node.key == key;
        });

        if(it != bucket.end())
        {
            bucket.erase(it);
            elementCount.fetch_sub(1, std::memory_order_release);
            return true;
        }

        return false;
    }

    // Remove all elements from the hash map
    void clear()
    {
        std::vector<std::unique_lock<std::shared_mutex>> locks;
        locks.reserve(mutexes.size());

        for(auto &mtx : mutexes)
        {
            locks.emplace_back(mtx);
        }

        for(auto &bucket : buckets)
        {
            bucket.clear();
        }

        elementCount.store(0, std::memory_order_release);
    }

    // Return the number of elements in the hash map
    std::size_t size() const noexcept
    {
        return elementCount.load(std::memory_order_acquire);
    }

    // Return true if the hash map has no elements
    bool empty() const noexcept
    {
        return size() == 0;
    }

    // Print to any ostream
    void print(std::ostream &os = std::cout) const
    {
        for(std::size_t i = 0; i < buckets.size(); ++i)
        {
            std::shared_lock lock(mutexes[i]);
            os << "Bucket " << i << ": ";

            for(const auto &node : buckets[i])
            {
                os << "(" << node.key << ", " << node.value << ") ";
            }

            os << "\n";
        }
    }
};

#endif // CONCURRENT_HASH_MAP_H
