# LRU

C++17 header-only LRU (Least Recently Used) cache library with O(1) get/put operations.

## Features

- **Header-only** — single include, no build step required
- **Template-based** — supports arbitrary key/value types
- **O(1) operations** — both `get` and `put` are constant time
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

    cache.put(4, "D");  // capacity exceeded, oldest entry (key 2) evicted

    return 0;
}
```

### Different Type Combinations

The cache works with any types that satisfy the requirements of `std::unordered_map`:

```cpp
LRU<std::string, int> visits(100);
visits.put("home", 5);
visits.put("about", 3);

auto v = visits.get("home");  // std::optional<int>
```

## API

### `LRU<K, V>`

A template class implementing an LRU cache with key type `K` and value type `V`.

#### Constructor

```cpp
LRU(size_t capacity)
```

Creates a cache with the given maximum capacity. When the cache is full and a new key is inserted, the least recently used entry is evicted.

#### `put(const K& key, const V& value)`

Inserts or updates an entry.

- If `key` already exists: the value is updated and the entry is marked as most recently used.
- If `key` is new and the cache is below capacity: the entry is added.
- If `key` is new and the cache is at capacity: the least recently used entry is evicted before insertion.

#### `get(const K& key) -> std::optional<V>`

Retrieves a value by key.

- If `key` exists: returns the value wrapped in `std::optional`, and marks the entry as most recently used.
- If `key` does not exist: returns `std::nullopt`. Recency is not modified.

#### `print() const`

Prints the cache contents to standard output in order from least to most recently used. Intended for debugging.

## Complexity

| Operation | Time | Space |
|-----------|------|-------|
| `put` | O(1) average | — |
| `get` | O(1) average | — |
| Total space | — | O(capacity) |

Time complexity is average-case due to `std::unordered_map`. Worst-case is O(N) under adversarial hash collisions, which is inherited from the standard library.

## Implementation

The cache combines a hash map and a doubly linked list:

- **`std::list<std::pair<K, V>>`** stores entries in order of recency. The front is the least recently used; the back is the most recently used.
- **`std::unordered_map<K, list_iterator>`** maps each key to its node in the list, enabling O(1) lookup.

On `get`, the entry's node is moved to the back of the list via `std::list::splice`, which relinks pointers without copying or invalidating iterators. On `put` with an existing key, the same splice operation is used. On `put` with a new key and full capacity, the front node is removed and the new entry is appended.

`std::list::splice` is crucial here: it preserves iterator validity, which means iterators stored in the hash map remain valid across reordering operations. This is what allows both `get` and `put` to achieve O(1) — a contiguous container like `std::vector` cannot support this pattern because reallocation would invalidate stored iterators.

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

The trade-off is increased compile time at the call site, but for a small library like this, it is negligible.

### Why `std::list` instead of a custom intrusive list?

`std::list` is standard, well-tested, and `splice` provides exactly the O(1) iterator-preserving move needed for LRU. A custom intrusive list could reduce memory allocations and improve cache locality, but at the cost of significantly more code and a less familiar API. This is a candidate for future optimization (see Trade-offs below).

## Trade-offs and Known Limitations

### Thread safety

This implementation is **not thread-safe**. Concurrent access from multiple threads will result in data races on both the list and the hash map.

A thread-safe variant would require synchronization. The straightforward approach is a single `std::mutex` guarding all operations, but this serializes all access. A `std::shared_mutex` does not help here because `get` is not read-only — it modifies recency order, making it a writer in practice. More sophisticated approaches (sharded locks, lock-free designs) trade complexity for throughput.

### Memory fragmentation

`std::list` allocates each node separately on the heap, which can fragment memory and reduces cache locality. For caches with millions of entries, this becomes measurable. Mitigations include:

- Using a custom allocator (e.g., a pool allocator) for the list.
- Replacing `std::list` with a custom intrusive list backed by a contiguous arena.

### Hash map worst case

`std::unordered_map` provides O(1) average but O(N) worst-case complexity under adversarial inputs. For cryptographically robust workloads, a different hash function or a tree-based map (with O(log N) bounds) may be more appropriate.

### Capacity is fixed

The capacity is set at construction and cannot be changed afterward. Resizing would require either rebuilding the cache or adding a `resize` method that evicts entries as needed.

## Future Work

- Thread-safe variant (`LRUSync<K, V>` or via a policy template parameter)
- TTL (time-to-live) support for automatic expiration
- Statistics tracking (hit rate, miss rate, eviction count)
- Custom allocator support
- Dynamic capacity adjustment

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
- Edge cases (capacity 1, repeated puts on same key)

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
