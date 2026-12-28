#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

namespace lithosdb {

struct Options {
    // Database initialization
    bool create_if_missing = true;

    // WAL safegauards (prevents corrupted length headings from resulting in Out-Of_Memory error on replay)
    std::size_t max_wal_record_bytes = 64 * 1024 * 1024; // 64 MiB

    // Memtable & compaction thresholds
    std::size_t memtable_size_bytes = 4 * 1024 * 1024;
    std::size_t block_cache_bytes = 16 * 1024 * 1024;
    std::size_t l0_compaction_trigger = 4;
    std::size_t l0_stop_writes_trigger = 12;
};

struct WriteOptions {
    // If true, fsync the WAL before acknowledging the write
    bool sync = true;
};

struct ReadOptions {
    // If true, verify block checksums when reading SSTable blocks.
    bool verify_checksums = true;

    // Optional upper-bound sequence number for snapshot reads
    std::optional<std::uint64_t> snapshot_seq = std::nullopt;
};
} // namespace lithosdb