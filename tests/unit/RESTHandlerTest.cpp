#include "RESTHandler.hpp"
#include "critical.hpp"
#include "rocksDbWrapper.hpp"
#include <gtest/gtest.h>

#define DB_TEST_PATH "./dummy_db_path"
#define HTTP_TEST_ADDRESS "127.0.0.1"
#define HTTP_TEST_PORT "60061"
#define SUCCESS_STATUS_CODE 200

/* Fixture class for the RESTHandler tests */
class RESTHandlerTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
    }

    void TearDown() override
    {
    }
};

/* Verify the constructor of the RESTHandler class */
TEST_F(RESTHandlerTest, ConstructorTest)
{
    /* Start database application */
    RocksDbWrapper rdwrapper(DB_TEST_PATH);
    /* Start REST API */
    RESTHandler handler(HTTP_TEST_ADDRESS, HTTP_TEST_PORT, rdwrapper);
    /* Wait for the server to be ready */
    usleep(150000);

    EXPECT_EQ(handler.getAddress(), HTTP_TEST_ADDRESS);
    EXPECT_EQ(handler.getPort(), HTTP_TEST_PORT);
    EXPECT_EQ(&handler.getRdWrapper(), &rdwrapper);
}

/* Verify the rdwrapper object is correctly initialized */
TEST_F(RESTHandlerTest, RdwrapperTest)
{
    /* Start database application */
    RocksDbWrapper rdwrapper(DB_TEST_PATH);
    /* Start REST API */
    RESTHandler handler(HTTP_TEST_ADDRESS, "60062", rdwrapper);
    /* Wait for the server to be ready */
    usleep(150000);

    rdwrapper.put("test_key", "test_value");

    std::string value;
    rdwrapper.get("test_key", value);

    EXPECT_EQ(value, "test_value");
}

/* Verify live HTTP GET endpoints (/test, /supplies, /alerts, and 404 failure path) */
TEST_F(RESTHandlerTest, EndpointsGETSuccessAndFailure)
{
    RocksDbWrapper rdwrapper(DB_TEST_PATH);
    rdwrapper.put("meat", "42");
    rdwrapper.put("NORTH", "3");

    RESTHandler handler(HTTP_TEST_ADDRESS, "60063", rdwrapper);
    usleep(200000);

    std::string testResp = handler.clientGET("/test");
    EXPECT_FALSE(testResp.empty());
    EXPECT_EQ(json::parse(testResp), "OK");

    std::string suppliesResp = handler.clientGET("/supplies");
    ASSERT_FALSE(suppliesResp.empty());
    json suppliesJson = json::parse(suppliesResp);
    EXPECT_EQ(suppliesJson["supplies"]["food"]["meat"], 42);

    std::string alertsResp = handler.clientGET("/alerts");
    ASSERT_FALSE(alertsResp.empty());
    json alertsJson = json::parse(alertsResp);
    EXPECT_EQ(alertsJson["alerts"]["north_entry"], 3);

    std::string notFoundResp = handler.clientGET("/nonexistent_endpoint");
    EXPECT_TRUE(notFoundResp.empty());

    rdwrapper.delete_("meat");
    rdwrapper.delete_("NORTH");
}
