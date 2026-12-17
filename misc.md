## Planned repository structure

``` text
lithosdb/
├── CMakeLists.txt
├── README.md
├── include/
│   └── lithosdb/
│       ├── db.h
│       ├── options.h
│       ├── status.h
│       └── write_batch.h
├── src/
│   ├── db.cpp
│   ├── wal.cpp
│   ├── memtable.cpp
│   ├── sstable.cpp
│   ├── bloom_filter.cpp
│   ├── block_cache.cpp
│   ├── compaction.cpp
│   ├── manifest.cpp
│   └── recovery.cpp
├── tests/
│   ├── wal_test.cpp
│   ├── recovery_test.cpp
│   ├── sstable_test.cpp
│   ├── compaction_test.cpp
│   └── concurrency_test.cpp
├── benchmarks/
│   ├── write_bench.cpp
│   ├── read_bench.cpp
│   └── mixed_bench.cpp
└── docs/
    ├── architecture.md
    ├── storage_format.md
    ├── durability.md
    └── benchmarks.md
```

## experiments to consider:

1.  Compare `std::map` with a skip-list Memtable, if time permits.
2.  Compare Bloom-filter-enabled and Bloom-filter-disabled lookups.
3.  Compare per-write WAL synchronization with group commit.
4.  Measure the impact of lock contention as thread count increases.
5.  Compare LithosDB with an established engine such as RocksDB only
    under clearly documented, comparable configurations.

## Definition of done

The initial project is complete when:

-   The documented API supports `Put`, `Get`, and `Delete`.
-   Data is persisted through the WAL and SSTables.
-   Recovery reconstructs the expected state after tested crashes.
-   Memtable flush and basic compaction work correctly.
-   Sequence numbers and tombstones preserve update and deletion
    semantics.
-   Concurrent workloads pass stress tests and sanitizer checks.
-   Benchmarks are reproducible and include latency distributions.
-   The README and design documents explain architecture, guarantees,
    limitations, and measured results.