## Six-week implementation roadmap

> **Project status:** Planned\
> **Initial scope:** Single-node, embedded key-value store\
> **Target implementation:** C++20 on Linux\
> **Initial development timeline:** 6 weeks

### Week 1 --- Foundation and WAL

**Objective:** Establish the build, testing, serialization, and recovery
foundation.

-   Create the CMake project using C++20.
-   Integrate GoogleTest.
-   Define `Status`, `Result`, and configuration types.
-   Implement binary record encoding and decoding.
-   Implement append-only WAL writes.
-   Add record checksums and record framing.
-   Implement WAL replay.
-   Test incomplete and corrupted trailing records.
-   Define and test the initial durability contract.

**Deliverable:** A small program that appends records, restarts, and
reconstructs the valid state from the WAL.

### Week 2 --- Memtable and SSTables

**Objective:** Build the core LSM-tree data structures.

-   Implement the Memtable using `std::map` initially.
-   Add sequence numbers and tombstones.
-   Define an SSTable file format.
-   Write sorted records into immutable SSTables.
-   Add an SSTable index.
-   Implement Memtable freezing and flushing.
-   Test persistence and lookups across restarts.

**Deliverable:** A persistent key-value engine that flushes Memtables
into SSTables and can read the data after restart.

### Week 3 --- Read optimization

**Objective:** Reduce the cost of reading data from disk.

-   Implement Bloom filters for SSTables.
-   Implement a block cache with a clear eviction policy.
-   Search the active and immutable Memtables and SSTables in the
    correct order.
-   Resolve multiple versions using sequence numbers.
-   Implement tombstone visibility.
-   Benchmark point lookups with and without Bloom filters and caching.

**Deliverable:** Correct point lookups across multiple SSTables with
measured read-path optimizations.

### Week 4 --- Concurrency

**Objective:** Support safe concurrent access.

-   Start with a simple, well-defined synchronization model.
-   Protect Memtable operations and database metadata.
-   Introduce immutable Memtables for background flushing.
-   Allow readers to access stable data while flushes run.
-   Publish completed SSTables safely.
-   Add multithreaded stress tests.
-   Run ThreadSanitizer and AddressSanitizer.

**Deliverable:** A concurrent implementation that passes stress tests
and sanitizer runs.

### Week 5 --- Compaction and recovery hardening

**Objective:** Manage accumulated SSTables and recover safely from
interrupted work.

-   Implement basic Level-0 to Level-1 compaction.
-   Merge sorted SSTables.
-   Resolve obsolete versions and tombstones safely.
-   Introduce a manifest or equivalent durable metadata mechanism.
-   Define safe file-publication and obsolete-file deletion ordering.
-   Test crashes during flush and compaction.
-   Verify recovery against expected database states.

**Deliverable:** A storage engine that compacts SSTables and recovers
from tested interruption scenarios.

### Week 6 --- Benchmarking and optimization

**Objective:** Produce reproducible performance evidence.

-   Build repeatable read, write, and mixed-workload benchmarks.
-   Measure throughput and p50, p95, and p99 latency.
-   Measure performance across different thread counts.
-   Track memory use and on-disk space.
-   Estimate write amplification and read amplification.
-   Profile CPU and lock contention with Linux tools such as `perf`.
-   Identify and fix at least one measured bottleneck.
-   Document hardware, workload, configuration, and methodology.

**Deliverable:** A tested, benchmarked, documented C++ storage engine
with reproducible results.