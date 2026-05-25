# LRU

C++17 header-only LRU (Least Recently Used) cache library with O(1) get/put operations, TTL support, and thread safety.

## Features

- **Header-only** — single include, no build step required
- **Template-based** — supports arbitrary key/value types
- **O(1) operations** — both `get` and `put` are constant time
- **TTL (Time-To-Live)** — per-item and per-cache expiration
- **Thread-safe** — concurrent access from multiple threads is safe
- **Statistics** — hit/miss/eviction counters built in
- **Standard library only** — no external dependencies
- **CMake integration** — `find_package` support for easy installation

## Requirements

- C++17 or later
- CMake 3.14 or later (for building examples/tests)

## Build

```bash
cmake -B build
cmake --build build
```

### Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `LRU_BUILD_EXAMPLES` | `ON` | Build example programs in `examples/` |
| `LRU_BUILD_TESTS` | `ON` | Build unit tests (downloads GoogleTest via FetchContent) |

To disable examples and tests:

```bash
cmake -B build -DLRU_BUILD_EXAMPLES=OFF -DLRU_BUILD_TESTS=OFF
```

## Usage

### Basic

```cpp
#include <lru/lru.hpp>
#include <iostream>
#include <string>

int main() {
    LRU<int, std::string> cache(3);

    cache.put(1, "A");
    cache.put(2, "B");
    cache.put(3, "C");

    auto r = cache.get(1);
    if (r) {
        std::cout << *r << std::endl;  // "A"
    }

    cache.put(4, "D");  // capacity exceeded, oldest entry evicted

    return 0;
}
```

### TTL

```cpp
using namespace std::chrono_literals;

LRU<int, std::string> cache(100);

// Per-item TTL
cache.put(1, "A", 5s);   // expires in 5 seconds

// Default TTL for all subsequent puts
cache.set_ttl(30s);
cache.put(2, "B");        // expires in 30 seconds
cache.put(3, "C", 10s);   // per-item TTL overrides default
```

Expired entries are removed lazily on access (when `get` is called).

### Statistics

```cpp
LRU<int, std::string> cache(100);
cache.put(1, "A");
cache.get(1);    // hit
cache.get(999);  // miss

auto s = cache.stats();
std::cout << "Hits: " << s.hits << "\n";
std::cout << "Misses: " << s.misses << "\n";
std::cout << "Evictions: " << s.evictions << "\n";
```

### Different Type Combinations

The cache works with any types that satisfy the requirements of `std::unordered_map`:

```cpp
LRU<std::string, int> visits(100);
visits.put("home", 5);
visits.put("about", 3);

auto v = visits.get("home");  // std::optional<int>
```

### Thread-safe Concurrent Access

```cpp
LRU<int, int> cache(1000);

std::vector<std::thread> threads;
for (int t = 0; t < 4; ++t) {
    threads.emplace_back([&cache, t]() {
        for (int i = 0; i < 100; ++i) {
            cache.put(t * 100 + i, i);
        }
    });
}
for (auto& th : threads) th.join();
```

## API

### `LRU<K, V>`

A template class implementing an LRU cache with key type `K` and value type `V`.

#### Constructor

```cpp
LRU(size_t capacity)
```

Creates a cache with the given maximum capacity.

#### `put(const K& key, const V& value, std::chrono::milliseconds ttl = 0ms)`

Inserts or updates an entry.

- If `key` already exists: value, TTL, and recency are all updated.
- If `key` is new and the cache is below capacity: the entry is added.
- If `key` is new and the cache is at capacity: the least recently used entry is evicted before insertion.
- If `ttl > 0`: per-item TTL applies (overrides default).
- If `ttl == 0` and `set_ttl` was called: default TTL applies.
- If both are zero: the entry never expires.

#### `get(const K& key) -> std::optional<V>`

Retrieves a value by key.

- If `key` exists and is not expired: returns the value and marks the entry as most recently used.
- If `key` does not exist or is expired: returns `std::nullopt`. Expired entries are removed.

#### `set_ttl(std::chrono::milliseconds ttl)`

Sets the default TTL applied to subsequent `put` calls when no per-item TTL is specified.

#### `erase(const K& key) -> bool`

Removes an entry. Returns `true` if the key existed.

#### `clear()`

Removes all entries.

#### `size() const -> size_t`

Returns the current number of entries.

#### `empty() const -> bool`

Returns `true` if the cache contains no entries.

#### `stats() const -> Stats`

Returns a snapshot of hit/miss/eviction counters.

```cpp
struct Stats {
    size_t hits;
    size_t misses;
    size_t evictions;
};
```

#### `print() const`

Prints the cache contents to standard output. Intended for debugging.

## Complexity

| Operation | Time | Space |
|-----------|------|-------|
| `put` | O(1) average | — |
| `get` | O(1) average | — |
| `erase` | O(1) average | — |
| Total space | — | O(capacity) |

Time complexity is average-case due to `std::unordered_map`. Worst-case is O(N) under adversarial hash collisions.

## Implementation

The cache combines a hash map and a doubly linked list:

- **`std::list<Entry>`** stores entries in order of recency. The front is the least recently used; the back is the most recently used. Each entry holds the key, value, and expiration time point.
- **`std::unordered_map<K, list_iterator>`** maps each key to its node in the list, enabling O(1) lookup.

On `get`, the entry's node is moved to the back of the list via `std::list::splice`, which relinks pointers without copying or invalidating iterators. On `put` with an existing key, the same splice operation is used. On `put` with a new key and full capacity, the front node is removed and the new entry is appended.

`std::list::splice` is crucial here: it preserves iterator validity, which means iterators stored in the hash map remain valid across reordering operations. This is what allows both `get` and `put` to achieve O(1) — a contiguous container like `std::vector` cannot support this pattern because reallocation would invalidate stored iterators.

### TTL

Each entry stores an absolute expiration time point (computed at insertion via `steady_clock::now() + ttl`). Expiration is checked **lazily** on `get`: if the entry is found in the hash map but its expiration time has passed, the entry is removed and `nullopt` is returned. This avoids the overhead of a background cleanup thread, at the cost of expired entries occupying memory until they are accessed.

`steady_clock` is used (rather than `system_clock`) to ensure monotonic time — TTL behavior is unaffected by system clock adjustments.

### Thread Safety

All public methods acquire a `std::mutex` for the duration of the call. Concurrent reads and writes are serialized, ensuring data race freedom. `stats()` returns a value (not a reference) so the returned snapshot is consistent even after the lock is released.

## Design Decisions

### Why hash + doubly linked list?

LRU requires two operations: O(1) lookup by key, and O(1) identification of the least recently used entry. Neither structure alone satisfies both:

- A hash map alone supports O(1) lookup, but tracking "oldest" requires scanning all entries — O(N).
- A linked list alone preserves order, but lookup is O(N).

Combining them lets each structure cover the other's weakness. The hash map handles lookup, the list handles ordering, and iterators connect the two.

### Why header-only?

Templates must be instantiated at the point of use, which means definitions must be visible to every translation unit that uses them. The alternatives are:

- **Explicit instantiation** in a `.cpp` file — restricts users to a predefined set of `<K, V>` combinations, defeating the purpose of templates.
- **Header-only** — definitions are available wherever the header is included.

Header-only also simplifies integration: no separate compilation step, no linking, just `#include`.

### Why lazy TTL cleanup?

A background cleanup thread would add complexity (lifecycle management, additional synchronization) and overhead even when no entries are expired. Lazy cleanup checks expiration only when an entry is actually accessed, keeping the implementation simple and the common path fast. The trade-off is that expired-but-unaccessed entries occupy memory until either accessed or evicted by capacity pressure.

### Why a single mutex?

A single `std::mutex` serializes all access, which is the simplest correct design. Alternatives like sharded locks (multiple mutexes for different key ranges) or lock-free structures would improve throughput under high contention but add significant complexity. For most use cases, a single mutex is sufficient and easier to reason about.

`std::shared_mutex` was considered but offers no real benefit here: `get` is not a pure read — it modifies recency order and may evict expired entries, making it effectively a writer.

## Trade-offs and Known Limitations

### Memory fragmentation

`std::list` allocates each node separately on the heap, which can fragment memory and reduces cache locality. For caches with millions of entries, this becomes measurable. Mitigations include using a custom allocator (pool allocator) for the list, or replacing `std::list` with a custom intrusive list backed by a contiguous arena.

### Hash map worst case

`std::unordered_map` provides O(1) average but O(N) worst-case complexity under adversarial inputs. For workloads requiring robust worst-case guarantees, a different hash function or a tree-based map (with O(log N) bounds) may be more appropriate.

### Lock contention

Under high contention, the single mutex can become a bottleneck. If the cache is read-heavy and contention is measurable, sharded locks or a concurrent hash map would help. For most workloads this is not an issue.

### Capacity is fixed

The capacity is set at construction and cannot be changed afterward. Resizing would require either rebuilding the cache or adding a `resize` method that evicts entries as needed.

## Future Work

- Sharded locks for higher concurrent throughput
- Eager (background) TTL cleanup as an opt-in mode
- Custom allocator support
- Dynamic capacity adjustment
- Additional eviction policies (LFU, ARC, 2Q)

## Testing

The library uses GoogleTest, fetched automatically via CMake's `FetchContent`.

```bash
cd build && ctest --output-on-failure
```

Test coverage includes:

- Basic `put`/`get` correctness
- Missing key returns `nullopt`
- Eviction when capacity is exceeded
- Recency updates on `get`
- Value updates on `put` with existing key
- Different `K`/`V` type combinations
- `size`, `empty`, `erase`, `clear` semantics
- Hit/miss/eviction statistics
- TTL expiration (per-item and default)
- Per-item TTL overrides default
- Lazy removal of expired entries
- Concurrent `put` and `get` from multiple threads

## Installation

To install the library system-wide:

```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=/path/to/install
cmake --build build
cmake --install build
```

Then in a consuming project's `CMakeLists.txt`:

```cmake
find_package(lru REQUIRED)
target_link_libraries(my_app PRIVATE lru::lru)
```
