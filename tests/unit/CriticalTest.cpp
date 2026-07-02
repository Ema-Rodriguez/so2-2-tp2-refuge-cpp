#include "critical.hpp"
#include "emergency.hpp"
#include "rocksDbWrapper.hpp"
#include <gtest/gtest.h>
#include <map>
#include <nlohmann/json.hpp>
#include <string>

using json = nlohmann::json;

#define DATABASE_PATH "./dummy_db_path"

/* Test empty alerts JSON */
TEST(CreateAlertsJSONTest, NoAlerts)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    json expectedJson = {{"alerts", {{"north_entry", 0}, {"east_entry", 0}, {"west_entry", 0}, {"south_entry", 0}}}};
    json result = createAlertsJSON(rdwrapper);

    EXPECT_EQ(result, expectedJson);
}

/* Test alerts JSON with some alerts */
TEST(CreateAlertsJSONTest, SomeAlerts)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);

    rdwrapper.put("NORTH", "5");
    rdwrapper.put("EAST", "10");
    json result = createAlertsJSON(rdwrapper);

    json expectedJson = {{"alerts", {{"north_entry", 5}, {"east_entry", 10}, {"west_entry", 0}, {"south_entry", 0}}}};

    EXPECT_EQ(result, expectedJson);

    rdwrapper.delete_("NORTH");
    rdwrapper.delete_("EAST");
}

/* Test function the checks for keys in the DB */
TEST(CheckValidOpsTest, KeyExists)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    rdwrapper.put("testKey", "7");

    EXPECT_EQ(checkValidOps(rdwrapper, "testKey"), 0);
}

/* Test function the checks for keys in the DB */
TEST(CheckValidOpsTest, KeyDoesNotExist)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    EXPECT_EQ(checkValidOps(rdwrapper, "nonExistentKey"), 1);
}

/* Test for function that returns a default value if key is not found */
TEST(GetValueOrDefaultTest, KeyExists)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    rdwrapper.put("testKey", "42");
    EXPECT_EQ(getValueOrDefault(rdwrapper, "testKey"), 42);
}

/* Test for function that returns a default value if key is not found */
TEST(GetValueOrDefaultTest, KeyDoesNotExist)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    EXPECT_EQ(getValueOrDefault(rdwrapper, "nonExistentKey"), 0);
}

/* Test for function that returns a default value if key is not found */
TEST(GetValueOrDefaultTest, InvalidValue)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    rdwrapper.put("testKey", "invalid");
    EXPECT_EQ(getValueOrDefault(rdwrapper, "testKey"), 0);
}

TEST(GetValueOrDefaultTest, OutOfRangeValue)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    rdwrapper.put("testKey", "99999999999999999999999999");
    EXPECT_EQ(getValueOrDefault(rdwrapper, "testKey"), 0);
}

/* Test the supplies JSON creation */
TEST(CreateSuppliesJSONTest, EmptySupplies)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    json expectedJson = {{"supplies",
                          {{"ammo", {{"pistol ammo", 0}, {"rifle ammo", 0}, {"shotgun ammo", 0}}},
                           {"food", {{"meat", 0}, {"vegetables", 0}, {"fruits", 0}, {"water", 0}}},
                           {"medicine", {{"antibiotics", 0}, {"analgesics", 0}, {"bandages", 0}}}}}};
    json result = createSuppliesJSON(rdwrapper);

    EXPECT_EQ(result, expectedJson);
}

/* Test the supplies JSON creation with some supplies */
TEST(CreateSuppliesJSONTest, SomeSupplies)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    rdwrapper.put("meat", "10");
    rdwrapper.put("antibiotics", "5");
    json expectedJson = {{"supplies",
                          {{"ammo", {{"pistol ammo", 0}, {"rifle ammo", 0}, {"shotgun ammo", 0}}},
                           {"food", {{"meat", 10}, {"vegetables", 0}, {"fruits", 0}, {"water", 0}}},
                           {"medicine", {{"antibiotics", 5}, {"analgesics", 0}, {"bandages", 0}}}}}};
    json result = createSuppliesJSON(rdwrapper);
    EXPECT_EQ(result, expectedJson);

    rdwrapper.delete_("meat");
    rdwrapper.delete_("antibiotics");
}

/* Test the update item function */
TEST(UpdateItemTest, ValidUpdate)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);

    rdwrapper.put("validPassword", "password123");
    EXPECT_EQ(updateItem(rdwrapper, "testKey", "newValue", "password123", "password123"), 0);

    std::string value;
    rdwrapper.get("testKey", value);
    EXPECT_EQ(value, "newValue");
}

/* Test the update item function with wrong authentication*/
TEST(UpdateItemTest, InvalidPassword)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    rdwrapper.put("validPassword", "password123");
    EXPECT_EQ(updateItem(rdwrapper, "testKey", "newValue", "wrongHost", "wrongPass"), 1);
}

/* Test the summary JSON creation */
TEST(CreateStateSummaryJSONTest, Summary)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    json expectedJson = {
        {"alerts", {{"north_entry", 0}, {"east_entry", 0}, {"west_entry", 0}, {"south_entry", 0}}},
        {"supplies",
         {{"ammo", {{"pistol ammo", 0}, {"rifle ammo", 0}, {"shotgun ammo", 0}}},
          {"food", {{"meat", 0}, {"vegetables", 0}, {"fruits", 0}, {"water", 0}}},
          {"medicine", {{"antibiotics", 0}, {"analgesics", 0}, {"bandages", 0}}}}},
    };
    json result = createStateSummaryJSON(rdwrapper);

    result.erase("emergency");
    expectedJson.erase("emergency");
    EXPECT_EQ(result, expectedJson);
}

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
