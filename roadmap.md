## Six-week implementation roadmap

> **Project status:** Planned\
> **Initial scope:** Single-node, embedded key-value store\
> **Target implementation:** C++20 on Linux\
> **Initial development timeline:** 6 weeks

### Week 1 --- Foundation and WAL

**Objective:** Establish the build, testing, serialization, and atomic
recovery foundation.

-   Create the CMake project using C++20 and configure AddressSanitizer /
    ThreadSanitizer build presets. ✅
-   Integrate GoogleTest and Google Benchmark. ✅
-   Define `Status`, `Result`, `Options`, `WriteOptions`, and
    `ReadOptions`. ✅
-   Implement binary record encoding and decoding with length and CRC32
    checksums.✅
-   Implement append-only WAL framing (`[length | CRC32 | record_type |
    seq | payload]`) and batch markers for atomic `WriteBatch` commits.
-   Implement WAL replay that discards incomplete or CRC-failing
    trailing records and partial batches.
-   Test torn tails, partial batches, and the synchronous `fsync`
    durability contract.

**Deliverable:** A tested CLI/library module that appends framed records
and atomic batches, restarts, and reconstructs valid state from the WAL.

### Week 2 --- Memtable, SSTables, and Manifest

**Objective:** Build the core LSM-tree on-disk format and durable
metadata tracking.

-   Define the abstract `Memtable` interface and implement an initial
    `std::map` shim (supporting `user_key asc, sequence_number desc`
    ordering and tombstones).
-   Define the SSTable layout: `[data blocks] [filter block] [index
    block] [footer]`.
-   Write sorted records into immutable SSTables with binary-searchable
    block indexes.
-   Implement `MANIFEST` / `CURRENT` metadata tracking and the atomic
    publication protocol (`fsync` SSTable → `fsync` dir → atomic
    `MANIFEST` swap → `fsync` dir).
-   Implement Memtable freezing, single-threaded flushing to L0, and WAL
    rotation tied to flushed sequence numbers.
-   Test persistence, tombstones, and restarts across flushed SSTables.

**Deliverable:** A single-threaded persistent key-value engine that
flushes Memtables into SSTables, updates `MANIFEST`, and recovers state
across restarts.

### Week 3 --- Read optimization

**Objective:** Implement multi-file version resolution and reduce disk
read overhead.

-   Implement Bloom filters in the SSTable filter block.
-   Implement a sharded, reference-counted block cache keyed by
    `(file_id, block_offset)` so concurrent lookups cannot race with
    eviction.
-   Search active Memtable, immutable Memtables, overlapping L0 SSTables
    (newest to oldest), and non-overlapping L1 SSTables in visibility
    order.
-   Resolve multiple versions using sequence numbers and enforce
    tombstone visibility.
-   Benchmark baseline point lookups with and without Bloom filters and
    block caching.

**Deliverable:** Correct multi-SSTable point lookups with Bloom filters,
a ref-counted block cache, and baseline read-path measurements.

### Week 4 --- Versions, flush, and compaction

**Objective:** Introduce immutable version lifetimes, background
flushing, and safe L0→L1 compaction.

-   Implement immutable `Version` snapshots and reference-counted file
    pinning so live SSTables and fds are never deleted while in use.
-   Move Memtable flushing onto a background worker thread using the
    atomic `MANIFEST` commit protocol.
-   Implement Level-0 to Level-1 compaction (starting with a serialized
    coordinator).
-   Gate version/tombstone garbage collection on both bottommost-key
    presence and the minimum active reader sequence watermark.
-   Add L0 file-count backpressure and write-stall thresholds.
-   Implement obsolete SSTable and WAL cleanup **only after** `MANIFEST`
    durability and `Version` unpinning.

**Deliverable:** A storage engine with background flushing, L0→L1
compaction, safe obsolete-file reclamation, and bounded L0 growth.

### Week 5 --- Concurrency and recovery hardening

**Objective:** Enable safe concurrent reads/writes, clean shutdown, and
verified crash resilience.

-   Swap the `std::map` shim for the **arena-backed concurrent skip
    list** Memtable (lock-free reads with acquire/release ordering and
    exact arena memory accounting).
-   Wire `DB::Open` and `DB::Close` with a strict draining state machine
    (reject new writes, drain/join background workers, sync metadata).
-   Add multithreaded read/write/delete/flush/compaction stress tests.
-   Add fault-injection tests simulating crashes during WAL writes,
    Memtable flushes, and `MANIFEST` updates.
-   Run full test suites under ThreadSanitizer and AddressSanitizer.

**Deliverable:** A TSan/ASan-clean concurrent engine with verified crash
recovery across interrupted flushes and compactions.

### Week 6 --- Benchmarking and optimization

**Objective:** Produce reproducible, apples-to-apples performance
evidence.

-   Build repeatable read, write, and mixed-workload benchmarks
    separating steady-state compaction runs from cold-cache/prefill
    runs.
-   Measure throughput and p50, p95, and p99 latency across 1, 2, 4, and
    8 threads.
-   Track memory use (arena + block cache), on-disk space overhead,
    write amplification, and read amplification.
-   Profile CPU usage and lock/I/O contention using `perf`.
-   Identify and fix at least one measured bottleneck.
-   Document hardware, OS, compiler flags, dataset sizes, cache warmth,
    and methodology.

**Deliverable:** A tested, benchmarked, documented C++20 storage engine
with reproducible results.