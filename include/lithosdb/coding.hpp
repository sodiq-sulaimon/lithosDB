#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace lithosdb {
    // Encoding (append little-endian bytes to dst)

    inline void PutFixed32(std::string* dst, std::uint32_t value) {
        dst->push_back(static_cast<char>(value & 0xFF));
        dst->push_back(static_cast<char>((value >> 8) & 0xFF));
        dst->push_back(static_cast<char>((value >> 16) & 0xFF));
        dst->push_back(static_cast<char>((value >> 24) & 0xFF));
    }

    inline void PutFixed64(std::string* dst, std::uint64_t value) {
        for (int i = 0; i < 8; ++i) {
            dst->push_back(static_cast<char>((value >> (i * 8)) & 0xFF));
        }
    }

    inline void PutLengthPrefixedSlice(std::string* dst, std::string_view slice) {
        PutFixed32(dst, static_cast<std::uint32_t>(slice.size()));
        dst->append(slice.data(), slice.size());
    }
}