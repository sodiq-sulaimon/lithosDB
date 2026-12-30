#include "lithosdb/coding.hpp"

#include <array>

namespace lithosdb {
namespace {
    std::array<std::uint32_t, 256> MakeCrc32Table() {
        std::array<std::uint32_t, 256> table{};
        constexpr std::uint32_t kPoly = 0xEDB88320u;

        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t crc = i;

            for (int j = 0; j < 8; ++j) {
                if (crc & 1u) {
                    crc = (crc >> 1) ^ kPoly;
                } else {
                    crc >>= 1;
                }
            }
            table[i] = crc;
        }
        return table;
    }
} // namespace

std::uint32_t Crc32(const char* data, std::size_t n) {
    static const std::array<std::uint32_t, 256> kTable = MakeCrc32Table();
    std::uint32_t crc = 0xFFFFFFFFu;
    
    for (std::size_t i = 0; i < n; ++i) {
        const auto byte = static_cast<unsigned char>(data[i]);
        crc = kTable[(crc ^ byte) & 0xFFu] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFFu;
}
} // namespace lithosdb