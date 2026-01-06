#pragma once
#include <vector>
#include <cstdint>
#include <random>
#include <utility>
#include <cstddef>

struct HashMapCharStats {
    inline static std::size_t put_calls = 0;
    inline static std::size_t new_inserts = 0;
    inline static std::size_t collision_inserts = 0;
    inline static std::size_t rehash_count = 0;

    static void reset() {
        put_calls = 0;
        new_inserts = 0;
        collision_inserts = 0;
        rehash_count = 0;
    }
};

template <typename V>
class HashMapChar {
public:
    explicit HashMapChar(std::size_t init_buckets = 16)
        : buckets_(init_buckets), n_elems_(0) {
        P_ = 1000000007ULL;

        std::random_device rd;
        std::mt19937_64 gen(rd());
        std::uniform_int_distribution<uint64_t> distA(1, P_ - 1);
        std::uniform_int_distribution<uint64_t> distB(0, P_ - 1);

        a_ = distA(gen);
        b_ = distB(gen);
    }

    V* get(unsigned char key) {
        auto &bucket = buckets_[index_of(key)];
        for (auto &e : bucket) {
            if (e.key == key) return &e.value;
        }
        return nullptr;
    }

    const V* get(unsigned char key) const {
        auto const &bucket = buckets_[index_of(key)];
        for (auto const &e : bucket) {
            if (e.key == key) return &e.value;
        }
        return nullptr;
    }

    void put(unsigned char key, V value) {
    HashMapCharStats::put_calls++;

    auto &bucket = buckets_[index_of(key)];

    // update if exists
    for (auto &e : bucket) {
        if (e.key == key) {
            e.value = std::move(value);
            return;
        }
    }

    // new insert
    if (!bucket.empty()) {
        HashMapCharStats::collision_inserts++; // inserting into non-empty bucket => collision
    }
    HashMapCharStats::new_inserts++;

    bucket.push_back(Entry{key, std::move(value)});
    ++n_elems_;

    if (load_factor() > 0.75) {
        rehash(buckets_.size() * 2);
    }
}

    bool contains(unsigned char key) const { return get(key) != nullptr; }

    std::size_t size() const { return n_elems_; }
    std::size_t bucket_count() const { return buckets_.size(); }

    double load_factor() const {
        if (buckets_.empty()) return 0.0;
        return static_cast<double>(n_elems_) / static_cast<double>(buckets_.size());
    }

    // Iterate all (key, value) pairs - mutable
    template <class F>
    void forEach(F&& func) {
        for (auto& bucket : buckets_) {
            for (auto& e : bucket) {
                func(e.key, e.value);
            }
        }
    }

    // Iterate all (key, value) pairs - const
    template <class F>
    void forEach(F&& func) const {
        for (auto const& bucket : buckets_) {
            for (auto const& e : bucket) {
                func(e.key, e.value);
            }
        }
    }

private:
    struct Entry {
        unsigned char key;
        V value;
    };

    std::vector<std::vector<Entry>> buckets_;
    std::size_t n_elems_;

    uint64_t P_;
    uint64_t a_;
    uint64_t b_;

    std::size_t index_of(unsigned char key) const {
        uint64_t x = static_cast<uint64_t>(key);
        uint64_t hv = ((a_ * x + b_) % P_);
        return static_cast<std::size_t>(hv % buckets_.size());
    }

    void rehash(std::size_t new_bucket_count) {
        HashMapCharStats::rehash_count++;
        std::vector<std::vector<Entry>> new_buckets(new_bucket_count);

        for (auto &bucket : buckets_) {
            for (auto &e : bucket) {
                uint64_t x = static_cast<uint64_t>(e.key);
                uint64_t hv = ((a_ * x + b_) % P_);
                std::size_t idx = static_cast<std::size_t>(hv % new_bucket_count);
                new_buckets[idx].push_back(std::move(e));
            }
        }

        buckets_ = std::move(new_buckets);
    }
};
