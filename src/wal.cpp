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
        return Status::IoError(std::strerror(errno));
    }

    const int rc = ::fsync(dir_fd);
    const int err = errno;
    ::close(dir_fd);
    if (rc < 0) {
        return Status::IoError(std::strerror(err));
    }
    return Status::Ok();
}

Status WriteAll(int fd, const char* data, std::size_t len) {
    std::size_t written = 0;
    while (written < len) {
        const ssize_t n = ::write(fd, data + written, len - written);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return Status::IoError(std::strerror(errno));
        }
        written += static_cast<std::size_t>(n);
    }
    return Status::Ok();
}
} // namespace
} // namespace lithosdb
