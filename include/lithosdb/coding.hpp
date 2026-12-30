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

    // Decoding (safe, bounds-checked little-endian reads)
    inline std::uint32_t DecodeFixed32(const char* ptr) {
        const auto* b = reinterpret_cast<const unsigned char*>(ptr); // ensures every byte stays in 0..255
        return (static_cast<std::uint32_t>(b[0])) | 
               (static_cast<std::uint32_t>(b[1]) << 8) |
               (static_cast<std::uint32_t>(b[2]) << 16) |
               (static_cast<std::uint32_t>(b[3]) << 24);
    }

    inline std::uint64_t DecodeFixed64(const char* ptr) {
        const auto* b = reinterpret_cast<const unsigned char*>(ptr);
        std::uint64_t result = 0;
        for (int i = 0; i < 8; ++i) {
            result |= (static_cast<std::uint64_t>(b[i]) << (i * 8));
        }
        return result;
    }

    // Advances *input past the decoded value. Returns false if input is too short.
    inline bool GetFixed32(std::string_view* input, std::uint32_t* value) {
        if (input->size() < 4) {
            return false;
        }
        *value = DecodeFixed32(input->data());
        input->remove_prefix(4);
        return true;
    }

    inline bool GetFixed64(std::string_view* input, std::uint64_t* value) {
        if (input->size() < 8) {
            return false;
        }
        *value = DecodeFixed64(input->data());
        input->remove_prefix(8);
        return true;
    }
    inline bool GetLengthPrefixedSlice(std::string_view* input, std::string_view* result) {
        std::uint32_t len = 0;
        if (!GetFixed32(input, &len)) {
            return false;
        }
        if (input->size() < len) {
            return false;
        }
        *result = input->substr(0, len);
        input->remove_prefix(len);
        return true;
    }

    // CRC32 Checksum (IEEE 802.3)

    // Computes a standard CRC32 checksum over [data, data + n).
    std::uint32_t Crc32(const char* data, std::size_t n);

    inline std::uint32_t Crc32(std::string_view data) {
        return Crc32(data.data(), data.size());
    }
} // namespace lithosdb