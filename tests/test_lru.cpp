#include <gtest/gtest.h>
#include <lru/lru.hpp>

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
