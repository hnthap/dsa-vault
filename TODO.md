# TODOs

Phase 1 represents our commitment - these structures will be implemented, tested, and maintained to the full standard described in the README. Phases 2 and 3 are possibilities that depend on community need and contributor involvement. We would rather have three perfectly implemented structures than fifteen mediocre ones.

## 1. Data Structures

- **Phase 1: Critical**
  - [x] Vector: `dsav_vec`
  - [ ] Ring Buffer: `dsav_ring`
  - [ ] Hash Map: `dsav_map`
- **Phase 2: Important**
  - [ ] Doubly Linked List: `dsav_list` (Standard List)
  - [ ] Linear Allocator: `dsav_arena`
- **Phase 3: Utilities**
  - [ ] Safe String: `dsav_str`
  - [ ] Singly Linked List: `dsav_slist` (Lightweight List)
  - [ ] Priority Queue: `dsav_heap` (Binary Max-Heap)
  - [ ] Ordered Map: `dsav_ordered_map` (RBT or Skip List)

## 2. Algorithms

- Safe Math: `dsav_math.h`
  - [ ] `dsav_add_overflow`
  - [ ] `dsav_mul_overflow`
- Search: `dsav_search.h`
  - [ ] `dsav_lower_bound` (returns the first index where `target >= key`)
  - [ ] `dsav_upper_bound` (returns the first index where `target > key`)
- Sort: `dsav_sort.h`
  - [ ] `dsav_merge_sort`
- Parsing: `dsav_parse.h`
  - [ ] `dsav_tokenize` (a reentrant, non-destructive tokenizer, replacing `strtok`)
  - [ ] `dsav_memmem` (searches for a byte sequence inside another byte sequence; length-aware; replacing `strstr`)

## Appendix A. Non-Goals

These functionalities will not be implemented:

- **Stack:** Vector with `push` and `pop` operations works like a Stack.
- **Queue:** Singly Linked List with `push_front` and `pop_back` works like a Queue.
- **Hash Set:** Hash Set is effectively Hash Map without the values (meaning just the keys are used).
- **Ordered Set:** Ordered Set is Ordered Map without the values (meaning just the keys are used).

Some axes that would not be worked on in the short term:

- **Concurrency:** If we worked to support concurrency, we would need to decide on a synchronization strategy (locks, lock-free, wait-free), and testing becomes exponentially harder because race conditions are non-deterministic. Most embedded systems are single-threaded or use explicit task switching, so they don't need thread-safe collections. Users of this project in multi-threaded environments must provide their own locking strategy.
- **Memory Fragmentation:** Some containers perform dynamic allocation which can fragment the heap over time. In long-running processes or systems with simple allocators, this may eventually cause allocation failures. Addressing this directly in the implementation is complex; users can mitigate this by pre-allocating expected capacity with reserve, avoid shrink unless necessary, or providing a custom allocator designed to handle frequent reallocation.
- **Performance Prioritization:** Safety-critical code prioritizes correctness over raw speed. We do not optimize away safety checks or provide unsafe fast-path alternatives. Every operation validates its inputs on every call. Users requiring maximum performance at the cost of safety should look elsewhere.
- **Platform-Specific Optimizations:** We do not use platform-specific optimizations or assembly language. All code is portable ANSI C90. Performance improvements must work across all platforms.
- **Standard Library Replacements:** We provide data structures and algorithms, not a complete standard library replacement. We depend on a working C90 environment.
