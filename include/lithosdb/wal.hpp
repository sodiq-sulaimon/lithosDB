#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "lithosdb/options.hpp"
#include "lithosdb/status.hpp"

namespace lithosdb {

enum class WalRecordType : std::uint8_t {
    kPut = 1,
    kDelete = 2,
    kBatchBegin = 3,
    kBatchEnd = 4,
};

struct WalRecord {
    WalRecordType type = WalRecordType::kPut;
    std::uint64_t seq = 0;
    std::string key;
    std::string value;
    std::uint32_t batch_count = 0; // used only when type == kBatchBegin
};

class WalWriter {
public:
    ~WalWriter();

    WalWriter(const WalWriter&) = delete; // copy not allowed
    WalWriter& operator=(const WalWriter&) = delete; // assignment not allowed to avoid sharing and accidentally closing the same fd_

    static Result<std::unique_ptr<WalWriter>> Open(const std::string& path);

    Status Append(const WalRecord& record, const WriteOptions& options = {});
    Status Sync();
    Status Close();

private:
    explicit WalWriter(int fd) : fd_(fd) {}
    int fd_ = -1;
};

// Replays all valid committed records from `path` into `out_records`.
// Stops cleanly at a truncated tail, corrupt length header, or CRC failure,
// discarding any uncommitted batch buffered at the end of the file.

Status ReplayWal(const std::string& path, 
                 const Options& options,
                 std::vector<WalRecord>* out_records);

} // namespace lithosdb