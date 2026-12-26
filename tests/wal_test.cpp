#include <gtest/gtest.h>
#include "lithosdb/status.hpp"

TEST(SmokeTest, BuildAndLinkWork) {
    EXPECT_EQ(lithosdb::Add(2, 3), 5);
}