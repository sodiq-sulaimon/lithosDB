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

-   A write-ahead log (WAL) with framing, checksums, and atomic batch
    recovery for durability.
-   An **arena-backed concurrent skip list** Memtable for fast updates,
    lock-free reads during writes, and predictable memory accounting.
-   Immutable Sorted String Tables (SSTables) for persistent, ordered
    data.
-   Bloom filters and indexes to reduce unnecessary disk reads.
-   A sharded, reference-counted block cache for frequently accessed
    data blocks.
-   Background flushing and Level-0 to Level-1 compaction to merge files
    and discard obsolete versions safely.
-   Concurrency controls with immutable `Version` pinning for safe
    access by multiple threads.

The project is intended to demonstrate storage-engine design and systems
engineering trade-offs. It is not intended to be a production-ready
replacement for an established database.

## Goals

### Primary goals

1.  Implement a persistent key-value API: `Put`, `Get`, `Delete`, and
    atomic `WriteBatch`.
2.  Recover committed data after process crashes and restarts, including
    interrupted flushes and compactions.
3.  Organize persistent data using an LSM-tree.
4.  Support concurrent reads and writes safely with lock-free Memtable
    reads and pinned `Version` snapshots.
5.  Implement SSTable indexing, Bloom filters, and reference-counted
    block caching.
6.  Implement background flushing and Level-0 to Level-1 compaction with
    L0 backpressure/stall thresholds.
7.  Measure throughput, latency (p50/p95/p99), memory use, and write/read
    amplification under documented steady-state and cold-cache runs.
8.  Document design decisions, correctness guarantees, and performance
    trade-offs.

### Non-goals for the initial version

To keep the six-week scope achievable, the first version will not
include:

-   Distributed replication or sharding.
-   A SQL parser or relational query engine.
-   A network protocol or remote client.
-   Multi-process coordination.
-   Cross-caller group commit (WAL durability is synchronous per commit
    in v1; atomic `WriteBatch` is supported).
-   Multiple advanced compaction strategies beyond L0→L1.
-   Production-grade operational tooling.

These may be considered as future extensions after the core engine is
correct and benchmarked.

## High-level architecture

``` text
                    Application
                         |
                  LithosDB API
             Put / Get / Delete / WriteBatch
                         |
                    DB Engine
          Sequencing, Version pinning, lifecycle
                  /              \
             Write path        Read path
                 |                 |
                WAL        Active Memtable (SkipList)
                 |                 |
             Memtable      Immutable Memtable(s)
                 |                 |
          Immutable SSTables <-- Block Cache (file_id, offset)
                 |
        Indexes and Bloom filters
                 |
             Disk storage (SSTables, MANIFEST, CURRENT)

       Background work:
       - Memtable flush (to L0 SSTable)
       - L0 -> L1 SSTable compaction
       - Obsolete-file cleanup (after Version unpin)
```

### Write path

1.  Receive a write operation (`Put`, `Delete`, or atomic `WriteBatch`).
2.  Assign monotonic sequence number(s).
3.  Encode and append framed record(s) with CRC checksums to the WAL.
4.  Synchronize the WAL (`fsync`) according to the configured
    `WriteOptions` durability policy before acknowledgment.
5.  Apply the operation(s) to the active **arena-backed concurrent skip
    list** Memtable (sorted by `user_key` ascending, `sequence_number`
    descending).
6.  Acknowledge the write only when its requested durability guarantee
    is satisfied.
7.  When the Memtable reaches its configured arena memory threshold,
    freeze it as immutable and schedule a background flush to an L0
    SSTable. Apply write backpressure/stalls if L0 file count exceeds
    the configured limit.
8.  Publish the completed SSTable via the atomic commit protocol
    (SSTable `fsync` → directory `fsync` → `MANIFEST` update/`rename` →
    directory `fsync`) before unlinking obsolete SSTables or WAL
    segments.

### Read path

A point lookup pins the current `Version` (an immutable snapshot of live
SSTables and their metadata) and checks data sources in visibility order:

1.  Active Memtable (lock-free skip-list traversal).
2.  Immutable Memtables awaiting flush (newest to oldest).
3.  Relevant SSTables from the pinned `Version` (checking overlapping L0
    files newest-to-oldest, then non-overlapping L1 files), using key
    ranges, Bloom filters, and indexes to avoid unnecessary reads.
4.  **Block cache** keyed by `(file_id, block_offset)` returning
    pinned/reference-counted block buffers before issuing disk reads.

If multiple versions exist, the visible value is the version with the
greatest sequence number valid for the read. A tombstone represents a
deletion and must prevent older values from reappearing.

### Flush and compaction

A full Memtable is frozen and written as a new immutable L0 SSTable.
Compaction merges sorted SSTables (L0→L1), resolves versions, and removes
obsolete records when it is safe to do so.

Compaction must preserve all values visible to active readers: older
versions and tombstones may only be dropped when their sequence number
is strictly older than the minimum active reader sequence watermark **and**
no lower level can hold a shadowed live version of that key.

## Core components

| Component           | Responsibility                                                                |
| :------------------ | :---------------------------------------------------------------------------- |
| DB API              | Public interface for opening, closing, reading, writing, and deleting         |
| WAL                 | Append-only framed operation log with CRCs and batch markers for recovery     |
| Memtable            | Arena-backed concurrent skip list (`user_key asc, seq desc`) for recent writes|
| SSTable             | Immutable, sorted on-disk table with data, index, filter, and footer blocks   |
| SSTable index       | Binary-searchable block index to locate data blocks                           |
| Bloom filter        | Probabilistic filter to test whether a key may exist in an SSTable            |
| Block cache         | Sharded, ref-counted cache keyed by `(file_id, block_offset)`                 |
| Flush manager       | Converts immutable Memtables into L0 SSTables and updates `MANIFEST`          |
| Compaction manager  | Merges L0→L1 SSTables, enforces L0 backpressure, and drops obsolete versions  |
| Manifest / metadata | Atomic `MANIFEST` / `CURRENT` version tracking for live files and DB state    |
| Recovery manager    | Reconstructs consistent state from `CURRENT`, `MANIFEST`, and WAL on startup  |

## On-disk layout & atomic commit protocol

*   **WAL framing:** `[length | CRC32 | record_type | seq | payload]`. Multi-key `WriteBatch` operations carry a batch header/count and commit marker; recovery discards incomplete or CRC-failing trailing records/batches.
*   **SSTable layout:** `[data blocks] [filter block (Bloom)] [index block] [footer]`.
*   **Atomic publication order:**
    1.  Write SSTable to a temporary file and `fsync` the file.
    2.  Rename temporary file to final SSTable name and `fsync` the parent directory.
    3.  Write updated `MANIFEST` snapshot, `fsync` it, atomically `rename` it into place (or update `CURRENT`), and `fsync` the parent directory.
    4.  Unlink obsolete SSTables and old WAL segments **only after** the new `MANIFEST` is durable and no active `Version` references them.

## Initial API

``` cpp
namespace lithosdb {

class DB {
public:
    static Result<std::unique_ptr<DB>> Open(const std::string& path,
                                            const Options& options = {});
    Status Put(const std::string& key,
               const std::string& value,
               const WriteOptions& options = {});
    Result<std::string> Get(const std::string& key,
                            const ReadOptions& options = {});
    Status Delete(const std::string& key,
                  const WriteOptions& options = {});
    Status WriteBatch(const WriteBatch& batch,
                      const WriteOptions& options = {});
    Status Close();
};

}
```

Errors are returned explicitly via `Status` and `Result`; storage
failures are never silently ignored. `Close()` transitions the database
to a draining state, rejects new operations, joins background flush and
compaction workers, and syncs metadata before releasing resources.

## Correctness invariants

Correctness takes priority over benchmark performance.

-   **Durability:** A write acknowledged as durable must survive a
    process crash, subject to the documented filesystem and hardware
    guarantees (including directory `fsync` on file creation/rename).
-   **Ordering:** Sequence numbers determine the order of updates to a
    key (`user_key asc, sequence_number desc`).
-   **Deletion & GC safety:** A tombstone must hide older values until
    no lower SSTable can hold a live version and no active reader holds
    an older sequence watermark.
-   **Batch atomicity:** Recovery applies an atomic `WriteBatch`
    completely or discards it entirely.
-   **Visibility & lifetimes:** Readers pin immutable `Version`
    snapshots and ref-counted cache blocks; background threads never
    unlink or free resources in use.
-   **Concurrency:** Concurrent operations must not cause data races,
    memory corruption, or invalid object lifetimes.
-   **Recovery:** Startup recovery handles incomplete trailing WAL
    records/batches and interrupted flush or compaction operations safely.

## Six-week milestone plan

1.  **Week 1 — Foundation and WAL:** CMake/C++20, GoogleTest, `Status`/`Result`/`Options`, WAL framing + CRC + batch markers, replay, and torn-tail tests.
2.  **Week 2 — Memtable, SSTables, and Manifest:** `std::map` shim behind the Memtable interface (with sequence numbers and tombstones), SSTable writer/reader + index, basic `MANIFEST`/`CURRENT`, and restart recovery.
3.  **Week 3 — Read Optimization:** Multi-file read path (version resolution, tombstones), Bloom filters, sharded/ref-counted block cache, and baseline read benchmarks.
4.  **Week 4 — Versions, Flush, and Compaction:** `Version` pinning, background flush, L0→L1 compaction (serialized coordinator first), L0 backpressure, and safe obsolete-file cleanup.
5.  **Week 5 — Concurrency and Hardening:** Swap in the arena-backed concurrent skip list Memtable, reader snapshots, `Close()` draining, crash-injection tests during flush/compaction, ASan, and TSan.
6.  **Week 6 — Benchmarking and Optimization:** Reproducible steady-state vs. cold-cache benchmarks, p50/p95/p99 latency, `perf`/contention profiling, targeted fixes, and final report.

## Technology stack

| Technology       | Purpose                                          |
| :--------------- | :----------------------------------------------- |
| C++20            | Core implementation                              |
| CMake            | Build configuration                              |
| Linux / POSIX    | File I/O and operating-system interfaces         |
| GoogleTest       | Unit and integration tests                       |
| Google Benchmark | Microbenchmarks                                  |
| AddressSanitizer | Memory error detection                           |
| ThreadSanitizer  | Data-race detection                              |
| `perf`           | CPU profiling                                    |
| Docker           | Reproducible development and testing environment |
| GitHub Actions   | Automated builds and tests                       |

## Benchmark plan

Performance claims will be based on reproducible measurements. The
machine, CPU, memory, storage device, operating system, compiler, build
mode, database configuration, dataset size, key/value sizes, prefill
state, compaction debt, and OS page-cache state (cold vs. warm) will be
recorded.

| Experiment       | Measurements                                               |
| :--------------- | :--------------------------------------------------------- |
| Write workload   | Writes/second, throughput, write latency (steady-state)    |
| Read workload    | Reads/second, throughput, read latency (cold vs. warm)     |
| Mixed workload   | Throughput and latency under a documented read/write ratio |
| Thread scaling   | Throughput and p99 latency at 1, 2, 4, and 8 threads       |
| Bloom filters    | False-positive rate and disk reads avoided                 |
| Block cache      | Hit rate and read latency                                  |
| Compaction       | Bytes read/written, duration, and write amplification      |
| Storage overhead | Live data size versus total disk usage                     |

## References

-   *Designing Data-Intensive Applications* — Martin Kleppmann.
-   *Database Internals* — Alex Petrov.
-   [RocksDB source code](https://github.com/facebook/rocksdb).
-   [LevelDB source code](https://github.com/google/leveldb).

## Future extensions

-   Group commit and configurable async WAL durability policies.
-   Range scans and iterators.
-   More advanced compaction strategies (e.g., leveled/tiered tuning).
-   Compression.
-   Long-lived snapshot reads.
-   A network service or distributed replication layer.

------------------------------------------------------------------------

**LithosDB — Built from the ground up. Engineered for performance and
reliability.**