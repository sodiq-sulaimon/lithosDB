#include <gtest/gtest.h>
#include "lithosdb/status.hpp"

#include <gtest/gtest.h>

#include "lithosdb/options.hpp"
#include "lithosdb/status.hpp"

TEST(CoreTypesTest, StatusBasics) {
    auto ok = lithosdb::Status::Ok();
    EXPECT_TRUE(ok.ok());
    EXPECT_EQ(ok.ToString(), "OK");

    auto err = lithosdb::Status::Corruption("bad crc");
    EXPECT_FALSE(err.ok());
    EXPECT_TRUE(err.is_corruption());
    EXPECT_EQ(err.ToString(), "Corruption: bad crc");
}

TEST(CoreTypesTest, ResultBasics) {
    lithosdb::Result<int> r_ok(42);
    ASSERT_TRUE(r_ok.ok());
    EXPECT_EQ(r_ok.value(), 42);

    lithosdb::Result<int> r_err(lithosdb::Status::NotFound("missing key"));
    ASSERT_FALSE(r_err.ok());
    EXPECT_TRUE(r_err.status().is_not_found());
}

TEST(CoreTypesTest, OptionDefaults) {
    lithosdb::WriteOptions write_opts;
    EXPECT_TRUE(write_opts.sync);

    lithosdb::ReadOptions read_opts;
    EXPECT_TRUE(read_opts.verify_checksums);
    EXPECT_FALSE(read_opts.snapshot_seq.has_value());
}