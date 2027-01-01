#include "lithosdb/wal.hpp"
#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <filesystem>

#include "lithosdb/coding.hpp"

namespace lithosdb {
namespace {

constexpr std::size_t kHeaderSize = 4 + 4 + 1 + 8; // length + crc + type + seq

Status FsyncParentDir(const std::string& path) {
    const std::filesystem::path p(path);
    const std::filesystem::path parent = p.has_parent_path() ? p.parent_path() : ".";
    const int dir_fd = ::open(parent.c_str(), O_RDONLY | O_DIRECTORY);

    if (dir_fd < 0) {
        return Status::IOError(std::strerror(errno));
    }

    const int rc = ::fsync(dir_fd);
    const int err = errno;
    ::close(dir_fd);
    if (rc < 0) {
        return Status::IOError(std::strerror(err));
    }
    return Status::Ok();
}
}
}
