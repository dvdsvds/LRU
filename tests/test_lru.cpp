#include <gtest/gtest.h>
#include <lru/lru.hpp>
#include <thread>
#include <chrono>

TEST(LRUBasic, PutAndGet) {
    LRU<int, std::string> cache(3); 
    cache.put(1, "A");

    auto r = cache.get(1);
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(*r, "A");
}

TEST(LRUBasic, GetMissingKey) {
    LRU<int, std::string> cache(3);
    auto r = cache.get(1);
    EXPECT_FALSE(r.has_value());
}

TEST(LRUEviction, EvictsOldestWhenFull) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");
    cache.put(4, "D");

    EXPECT_FALSE(cache.get(1).has_value());
    EXPECT_TRUE(cache.get(2).has_value());
    EXPECT_TRUE(cache.get(3).has_value());
    EXPECT_TRUE(cache.get(4).has_value());
}

TEST(LRUOrdering, GetMakesKeyMostRecent) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");

    cache.get(1);
    cache.put(4, "D");

    EXPECT_TRUE(cache.get(1).has_value());
    EXPECT_FALSE(cache.get(2).has_value());
    EXPECT_TRUE(cache.get(3).has_value());
    EXPECT_TRUE(cache.get(4).has_value());
}

TEST(LRUUpdate, PutOnExistingKeyUpdatesValue) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(1, "Z");

    auto r1 = cache.get(1);
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(*r1, "Z");
}

TEST(LRUEdgeCase, CapacityOne) {
    LRU<int, std::string> cache(1);
    cache.put(1, "A");
    cache.put(2, "B");

    auto r = cache.get(1);
    EXPECT_FALSE(r.has_value());

    auto r1 = cache.get(2);
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(*r1, "B");
}

TEST(LRUSize, EmptyInitially) {
    LRU<int, std::string> cache(3);
    EXPECT_EQ(cache.size(), 0);
    EXPECT_TRUE(cache.empty());
}

TEST(LRUSize, SizeIncreasesOnPut) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");

    EXPECT_EQ(cache.size(), 2);
    EXPECT_FALSE(cache.empty());
}

TEST(LRUSize, SizeStaysAtCapacity) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");
    cache.put(4, "D");

    EXPECT_EQ(cache.size(), 3);
}

TEST(LRUErase, EraseExistingKey) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");
     
    EXPECT_TRUE(cache.erase(1));
    EXPECT_FALSE(cache.get(1).has_value());
}

TEST(LRUErase, EraseMissingKey) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");
     
    EXPECT_FALSE(cache.erase(4));
    EXPECT_EQ(cache.size(), 3);
}

TEST(LRUErase, EraseDecreasesSize) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");
    EXPECT_EQ(cache.size(), 3);     

    cache.erase(2);
    EXPECT_EQ(cache.size(), 2);
}

TEST(LRUClear, ClearEmptiesCache) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");

    cache.clear();
    EXPECT_EQ(cache.size(), 0);
    EXPECT_TRUE(cache.empty());
}

TEST(LRUClear, AfterClearPutWorks) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");

    cache.clear();
    cache.put(4, "D");

    auto r = cache.get(4);
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(*r, "D");
    EXPECT_EQ(cache.size(), 1);
}

TEST(LRUStats, InitiallyZero) {
    LRU<int, std::string> cache(3);
    auto s = cache.stats();

    EXPECT_EQ(s.hits, 0);
    EXPECT_EQ(s.misses, 0);
    EXPECT_EQ(s.evictions, 0);
}

TEST(LRUStats, GetHitIncrementsHits) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");

    cache.get(1);

    auto s = cache.stats();
    EXPECT_EQ(s.hits, 1);
}

TEST(LRUStats, GetMissIncrementsMisses) {
    LRU<int, std::string> cache(3);

    cache.get(1);

    auto s = cache.stats();
    EXPECT_EQ(s.misses, 1);
}

TEST(LRUStats, PutWithEvictionIncrementsEvictions) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");
    cache.put(4, "D");

    auto s = cache.stats();
    EXPECT_EQ(s.evictions, 1);
}

TEST(LRUStats, PutOnExistingKeyDoesNotEvict) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");
    cache.put(1, "Z");

    auto s = cache.stats();
    EXPECT_EQ(s.evictions, 0);
}

using namespace std::chrono_literals;

TEST(LRUTTL, PutWithTTLExpires) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A", 50ms);
    
    std::this_thread::sleep_for(100ms);

    auto r = cache.get(1);
    ASSERT_FALSE(r.has_value());
}

TEST(LRUTTL, PutWithTTLValidBeforeExpiry) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A", 50ms);
    
    std::this_thread::sleep_for(25ms);

    auto r = cache.get(1);
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(*r, "A");
}

TEST(LRUTTL, PutWithoutTTLNeverExpires) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A");
    
    std::this_thread::sleep_for(100ms);

    auto r = cache.get(1);
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(*r, "A");
}

TEST(LRUTTL, SetTTLAppliesToAllPuts) {
    LRU<int, std::string> cache(3);
    cache.set_ttl(50ms);
    cache.put(1, "A");

    std::this_thread::sleep_for(100ms);

    auto r = cache.get(1);
    ASSERT_FALSE(r.has_value());
}

TEST(LRUTTL, PerItemTTLOverridesDefault) {
    LRU<int, std::string> cache(3);
    cache.set_ttl(100ms);
    cache.put(1, "A", 30ms);

    std::this_thread::sleep_for(50ms);

    auto r = cache.get(1);
    EXPECT_FALSE(r.has_value());
}

TEST(LRUTTL, ExpiredGetIncrementsMisses) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A", 30ms);

    std::this_thread::sleep_for(50ms);

    cache.get(1);
    EXPECT_EQ(cache.stats().misses, 1);
}

TEST(LRUTTL, ExpiredItemRemovedFromCache) {
    LRU<int, std::string> cache(3);
    cache.put(1, "A", 30ms);

    EXPECT_EQ(cache.size(), 1);
    std::this_thread::sleep_for(50ms);

    cache.get(1);
    EXPECT_EQ(cache.size(), 0);
}

TEST(LRUThread, ConcurrentPuts) {
    LRU<int, int> cache(1000);

    std::vector<std::thread> threads;
    for(int t = 0; t < 4; ++t) {
        threads.emplace_back([&cache, t]() {
            for(int i = 0; i < 100; ++i) {
                cache.put(t * 100 + i, i);
            }
        });
    }

    for(auto& th : threads) {
        th.join();
    }

    EXPECT_EQ(cache.size(), 400);
}

TEST(LRUThread, ConcurrentPutsAndGets) {
    LRU<int, int> cache(1000);

    std::vector<std::thread> threads;
    for(int t = 0; t < 4; ++t) {
        threads.emplace_back([&cache, t]() {
            for(int i = 0; i < 500; ++i) {
                if(t < 2) cache.put(t * 500 + i, i);
                else cache.get(i);
            }
        });
    }

    for(auto& th : threads) {
        th.join();
    }

    EXPECT_EQ(cache.size(), 1000);
}
