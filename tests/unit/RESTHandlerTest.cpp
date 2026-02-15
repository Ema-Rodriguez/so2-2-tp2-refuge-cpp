#include "RESTHandler.hpp"
#include "critical.hpp"
#include "rocksDbWrapper.hpp"
#include <gtest/gtest.h>

#define DB_TEST_PATH "./dummy_db_path"
#define HTTP_TEST_ADDRESS "0.0.0.0"
#define HTTP_TEST_PORT "60060"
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
    sleep(1);

    EXPECT_EQ(handler.getAddress(), HTTP_TEST_ADDRESS);
    EXPECT_EQ(handler.getPort(), HTTP_TEST_PORT);
}

/* Verify the rdwrapper object is correctly initialized */
TEST_F(RESTHandlerTest, RdwrapperTest)
{
    /* Start database application */
    RocksDbWrapper rdwrapper(DB_TEST_PATH);
    /* Start REST API */
    RESTHandler handler(HTTP_TEST_ADDRESS, HTTP_TEST_PORT, rdwrapper);
    /* Wait for the server to be ready */
    sleep(1);

    rdwrapper.put("test_key", "test_value");

    std::string value;
    rdwrapper.get("test_key", value);

    EXPECT_EQ(value, "test_value");
}
