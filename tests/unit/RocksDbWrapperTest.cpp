#include "rocksDbWrapper.hpp"
#include <gtest/gtest.h>

TEST(RocksDbWrapperTest, PutGetDeleteLifecycle)
{
    RocksDbWrapper db("./dummy_db_wrapper_test");

    db.put("sample_key", "sample_val");
    std::string out;
    EXPECT_TRUE(db.get("sample_key", out));
    EXPECT_EQ(out, "sample_val");

    db.delete_("sample_key");
    std::string missing;
    EXPECT_FALSE(db.get("sample_key", missing));
}

TEST(RocksDbWrapperTest, InvalidPathThrows)
{
    EXPECT_THROW(RocksDbWrapper("/nonexistent_root_dir_xyz/blocked/db"), std::runtime_error);
}
