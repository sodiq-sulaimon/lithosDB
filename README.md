# LithosDB

**A persistent, concurrent, high-performance key-value storage engine
written in C++20.**

LithosDB is an educational systems-engineering project that explores how
modern storage engines manage data across memory and persistent storage.
It uses a Log-Structured Merge Tree (LSM-tree) architecture to support
efficient writes, point lookups, crash recovery, and background
compaction.

------------------------------------------------------------------------

## Problem statement

Applications need to store data reliably and retrieve it efficiently,
often while handling many concurrent operations. A simple append-only
file can preserve updates, but it becomes difficult to provide efficient
lookups, control storage growth, coordinate concurrent access, and
recover correctly after a crash.

LithosDB aims to address these problems by providing a small persistent
key-value storage engine with:

-   A write-ahead log (WAL) for recovery and durability.
-   An in-memory Memtable for fast updates and lookups.
-   Immutable Sorted String Tables (SSTables) for persistent, ordered
    data.
-   Bloom filters and indexes to reduce unnecessary disk reads.
-   A block cache for frequently accessed data.
-   Background compaction to merge files and discard obsolete versions.
-   Concurrency controls for safe access by multiple threads.

The project is intended to demonstrate storage-engine design and systems
engineering trade-offs. It is not intended to be a production-ready
replacement for an established database.

## Goals

### Primary goals

1.  Implement a persistent key-value API: `Put`, `Get`, and `Delete`.
2.  Recover committed data after process crashes and restarts.
3.  Organize persistent data using an LSM-tree.
4.  Support concurrent reads and writes safely.
5.  Implement SSTable indexing, Bloom filters, and block caching.
6.  Implement background flushing and a basic compaction strategy.
7.  Measure throughput, latency, memory use, and storage overhead.
8.  Document design decisions, correctness guarantees, and performance
    trade-offs.

### Non-goals for the initial version

To keep the six-week scope achievable, the first version will not
include:

-   Distributed replication or sharding.
-   A SQL parser or relational query engine.
-   A network protocol or remote client.
-   Multi-process coordination.
-   Multiple advanced compaction strategies.
-   Production-grade operational tooling.

These may be considered as future extensions after the core engine is
correct and benchmarked.

## High-level architecture

``` text
                    Application
                         |
                  LithosDB API
             Put / Get / Delete / Batch
                         |
                    DB Engine
          Sequencing, coordination, visibility
                  /              \
             Write path        Read path
                 |                 |
                WAL             Memtable
                 |                 |
             Memtable          Block cache
                 |                 |
          Immutable SSTables <-----+
                 |
        Indexes and Bloom filters
                 |
             Disk storage

       Background work:
       - Memtable flush
       - SSTable compaction
       - Obsolete-file cleanup
```

### Write path

1.  Receive a write operation.
2.  Assign it a sequence number.
3.  Append a record to the WAL.
4.  Synchronize the WAL according to the configured durability policy.
5.  Apply the operation to the active Memtable.
6.  Acknowledge the write only when its requested durability guarantee
    is satisfied.
7.  When the Memtable reaches its configured threshold, make it
    immutable and flush it to an SSTable.
8.  Publish the completed SSTable through durable metadata before
    reclaiming files or logs that are no longer needed.

The initial implementation will use synchronous WAL persistence
(`fsync`) before acknowledging
a durable write. Group commit may be added later as a performance
optimization.

### Read path

A point lookup checks data sources in visibility order:

1.  Active Memtable.
2.  Immutable Memtables awaiting flush.
3.  Relevant SSTables, using metadata, Bloom filters, and indexes to
    avoid unnecessary reads.
4.  Block cache where applicable.

If multiple versions exist, the visible value is the version with the
greatest sequence number that is valid for the read. A tombstone
represents a deletion and must prevent older values from reappearing.

### Flush and compaction

A full Memtable is frozen and written as a new immutable SSTable.
Compaction merges sorted SSTables, resolves versions, and removes
obsolete records when it is safe to do so.

Compaction must preserve all values that remain visible to readers and
must not expose partially written output files.

## Core components
``` text
  +---------------------+-----------------------------------------------------------------------+
| Component           | Responsibility                                                        |
+=====================+=======================================================================+
| DB API              | Public interface for opening, closing, reading, writing, and deleting |
+---------------------+-----------------------------------------------------------------------+
| WAL                 | Append-only operation log used for recovery                           |
+---------------------+-----------------------------------------------------------------------+
| Memtable            | In-memory ordered representation of recent writes                     |
+---------------------+-----------------------------------------------------------------------+
| SSTable             | Immutable, sorted on-disk table                                       |
+---------------------+-----------------------------------------------------------------------+
| SSTable index       | Helps locate data blocks                                              |
+---------------------+-----------------------------------------------------------------------+
| Bloom filter        | Tests whether a key may exist in an SSTable                           |
+---------------------+-----------------------------------------------------------------------+
| Block cache         | Caches frequently accessed disk blocks                                |
+---------------------+-----------------------------------------------------------------------+
| Flush manager       | Converts immutable Memtables into SSTables                            |
+---------------------+-----------------------------------------------------------------------+
| Compaction          | Merges SSTables and removes obsolete versions                         |
+---------------------+-----------------------------------------------------------------------+
| Manifest / metadata | Tracks the set of live files and database state                       |
+---------------------+-----------------------------------------------------------------------+
| Recovery manager    | Reconstructs a consistent state during startup                        |
+---------------------+-----------------------------------------------------------------------+
```

## Initial API

The public interface will be as follows:

``` cpp
namespace lithosdb {

class DB {
public:
    Status Open(const std::string& path);
    Status Put(const std::string& key, const std::string& value);
    Result<std::string> Get(const std::string& key);
    Status Delete(const std::string& key);
    Status WriteBatch(const WriteBatch& batch);
    Status Close();
};

}
```

The exact `Status`, `Result`, `Options`, and `WriteBatch` types will be
defined during implementation. Errors is returned explicitly;
storage failures will not be silently ignored.

## Correctness invariants

Correctness takes priority over benchmark performance.

-   **Durability:** A write acknowledged as durable must survive a
    process crash, subject to the documented filesystem and hardware
    guarantees.
-   **Ordering:** Sequence numbers determine the order of updates to a
    key.
-   **Deletion:** A tombstone must hide older values until it is safe to
    remove the tombstone.
-   **Batch atomicity:** If atomic batches are supported, recovery must
    apply a batch completely or not apply it.
-   **Visibility:** Readers must not observe partially published
    SSTables or inconsistent metadata.
-   **Compaction safety:** Compaction must preserve the latest visible
    version of each key.
-   **Concurrency:** Concurrent operations must not cause data races,
    memory corruption, or invalid object lifetimes.
-   **Recovery:** Startup recovery must handle incomplete trailing WAL
    records and interrupted background operations safely.

The implementation will define precisely when a write is considered
successful and what `Close()` guarantees.

## Technology stack

``` text
+------------------+--------------------------------------------------+
| Technology       | Purpose                                          |
+==================+==================================================+
| C++20            | Core implementation                              |
+------------------+--------------------------------------------------+
| CMake            | Build configuration                              |
+------------------+--------------------------------------------------+
| Linux / POSIX    | File I/O and operating-system interfaces         |
+------------------+--------------------------------------------------+
| GoogleTest       | Unit and integration tests                       |
+------------------+--------------------------------------------------+
| Google Benchmark | Microbenchmarks                                  |
+------------------+--------------------------------------------------+
| AddressSanitizer | Memory error detection                           |
+------------------+--------------------------------------------------+
| ThreadSanitizer  | Data-race detection                              |
+------------------+--------------------------------------------------+
| `perf`           | CPU profiling                                    |
+------------------+--------------------------------------------------+
| Docker           | Reproducible development and testing environment |
+------------------+--------------------------------------------------+
| GitHub Actions   | Automated builds and tests                       |
+------------------+--------------------------------------------------+
```


## Benchmark plan

Performance claims will be based on reproducible measurements.The machine, CPU, memory, storage device, operating system, compiler,
build mode, database configuration, dataset size, key/value sizes, and
workload distribution will be recorded.

``` text
+------------------+------------------------------------------------------------+
| Experiment       | Measurements                                               |
+==================+============================================================+
| Write workload   | Writes/second, throughput, write latency                   |
+------------------+------------------------------------------------------------+
| Read workload    | Reads/second, throughput, read latency                     |
+------------------+------------------------------------------------------------+
| Mixed workload   | Throughput and latency under a documented read/write ratio |
+------------------+------------------------------------------------------------+
| Thread scaling   | Throughput and p99 latency at 1, 2, 4, and 8 threads       |
+------------------+------------------------------------------------------------+
| Bloom filters    | False-positive rate and disk reads avoided                 |
+------------------+------------------------------------------------------------+
| Block cache      | Hit rate and read latency                                  |
+------------------+------------------------------------------------------------+
| Compaction       | Bytes read/written, duration, and write amplification      |
+------------------+------------------------------------------------------------+
| Storage overhead | Live data size versus total disk usage                     |
+------------------+------------------------------------------------------------+
```

## References

-   *Designing Data-Intensive Applications* --- Martin Kleppmann.
-   *Database Internals* --- Alex Petrov.
-   [RocksDB source code](https://github.com/facebook/rocksdb).
-   [LevelDB source code](https://github.com/google/leveldb).

Use these references to understand design choices; implement LithosDB
independently and document where its simplified design differs.


## Future extensions
-   Group commit and configurable WAL durability policies.
-   Write batching.
-   Skip-list Memtable.
-   Range scans and iterators.
-   More advanced compaction strategies.
-   Compression.
-   Snapshot reads.
-   More sophisticated concurrency and memory-reclamation strategies.
-   A network service or distributed replication layer.

------------------------------------------------------------------------

**LithosDB --- Built from the ground up. Engineered for performance and
reliability.**
