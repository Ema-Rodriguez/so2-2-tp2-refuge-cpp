#include "emergency.hpp"
#include "rocksDbWrapper.hpp"
#include <ctime>
#include <fstream>
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include <random>
#include <sys/file.h>
#include <unistd.h>

using json = nlohmann::json;

#define DATABASE_PATH "./dummy_db_path"

/*Tests for tempGenerator function */
TEST(SensorLogTest, TempGenerator)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    sensorLog sensor(rdwrapper);

    for (int i = 0; i < 5; ++i)
    {
        double temp = sensor.tempGenerator();
        EXPECT_GE(temp, MIN_TEMP);
        EXPECT_LE(temp, MAX_TEMP + 3);
    }
}

/* Tests for generateDirection function */
TEST(SensorLogTest, GenerateDirection)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    sensorLog sensor(rdwrapper);

    EXPECT_EQ(sensor.generateDirection(1), "NORTH");
    EXPECT_EQ(sensor.generateDirection(2), "SOUTH");
    EXPECT_EQ(sensor.generateDirection(3), "WEST");
    EXPECT_EQ(sensor.generateDirection(4), "EAST");
}

/* Tests for updateTemp function */
TEST(SensorLogTest, UpdateTemp)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    sensorLog sensor(rdwrapper);

    /* Direction is not in the database initially */
    EXPECT_EQ(sensor.updateTemp("NORTH"), 1);

    /* Add a key and update it's value */
    rdwrapper.put("NORTH", "1");
    EXPECT_EQ(sensor.updateTemp("NORTH"), 2);

    rdwrapper.put("NORTH", "5");
    EXPECT_EQ(sensor.updateTemp("NORTH"), 6);

    rdwrapper.delete_("NORTH");
}

/* Tests for createEmergenciesJSON function */
TEST(EmergenciesJSONTest, CreateEmergenciesJSON)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);

    rdwrapper.put("last_keepalived", "2024-05-30 10:00:00");
    rdwrapper.put("last_event", "Some event");

    json expectedJson = {{"emergency", {{"last_keepalived", "2024-05-30 10:00:00"}, {"last_event", "Some event"}}}};

    json result = createEmergenciesJSON(rdwrapper);
    EXPECT_EQ(result, expectedJson);

    rdwrapper.delete_("last_keepalived");
    rdwrapper.delete_("last_event");
}

/* Tests for refugeLog function */
TEST(RefugeLogTest, RefugeLog)
{
    RocksDbWrapper rdwrapper(DATABASE_PATH);
    std::string test_log = "Test log entry";

    refugeLog(test_log, 0, rdwrapper);

    std::ifstream file(REFUGE_LOG);
    ASSERT_TRUE(file.is_open());

    std::string last_line;
    std::string line;
    while (std::getline(file, line))
    {
        last_line = line;
    }

    file.close();

    EXPECT_NE(last_line.find(test_log), std::string::npos);

    std::string last_event;
    rdwrapper.get("last_event", last_event);
    EXPECT_EQ(last_event, test_log);
}

// int main(int argc, char **argv)
//{
//     ::testing::InitGoogleTest(&argc, argv);
//     return RUN_ALL_TESTS();
// }
