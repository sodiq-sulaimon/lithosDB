#include <gtest/gtest.h>

#include "lithosdb/coding.hpp"

TEST(CodingTest, Fixed32AndFixed64RoundTrip) {
    std::string buf;
    lithosdb::PutFixed32(&buf, 0x12345678u);
    lithosdb::PutFixed64(&buf, 0x0102030405060708ull);

    std::string_view in = buf;
    std::uint32_t v32 = 0;
    std::uint64_t v64 = 0;

    ASSERT_TRUE(lithosdb::GetFixed32(&in, &v32));
    ASSERT_TRUE(lithosdb::GetFixed64(&in, &v64));
    EXPECT_EQ(v32, 0x12345678u);
    EXPECT_EQ(v64, 0x0102030405060708ull);
    EXPECT_TRUE(in.empty());
}

TEST(CodingTest, LengthPrefixedSliceRoundTripAndTruncation) {
    std::string buf;
    lithosdb::PutLengthPrefixedSlice(&buf, "user:42");
    lithosdb::PutLengthPrefixedSlice(&buf, "alice");

    std::string_view in = buf;
    std::string_view key, val;

    ASSERT_TRUE(lithosdb::GetLengthPrefixedSlice(&in, &key));
    ASSERT_TRUE(lithosdb::GetLengthPrefixedSlice(&in, &val));
    EXPECT_EQ(key, "user:42");
    EXPECT_EQ(val, "alice");
    EXPECT_TRUE(in.empty());

    // Truncated input must return false instead of reading out of bounds.
    std::string_view truncated(buf.data(), 5);
    std::string_view out;
    EXPECT_FALSE(lithosdb::GetLengthPrefixedSlice(&truncated, &out));
}

TEST(CodingTest, Crc32KnownVectorAndBitFlip) {
    // Standard IEEE 802.3 CRC32 test vector for "123456789"
    EXPECT_EQ(lithosdb::Crc32("123456789"), 0xCBF43926u);

    std::string payload = "lithosdb-wal-record";
    const auto original_crc = lithosdb::Crc32(payload);

    payload[4] ^= 0x01;  // Flip a single bit
    EXPECT_NE(lithosdb::Crc32(payload), original_crc);
}