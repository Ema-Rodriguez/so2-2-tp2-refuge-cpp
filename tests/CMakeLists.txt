cmake_minimum_required(VERSION 3.10)

# Include directories for headers
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../lib/emergency/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../lib/critical/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../lib/cppSocket/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../lib/rocksDbWrapper/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../lib/cannyEdgeFilter/include)

# Enable coverage flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address,leak,undefined -fno-sanitize=vptr -fno-omit-frame-pointer -fprofile-arcs -ftest-coverage -frtti")
set(CMAKE_CXX_FLAGS_DEBUG "-g --coverage -fsanitize=address,leak,undefined -fno-sanitize=vptr -fno-omit-frame-pointer -fprofile-arcs -ftest-coverage -frtti")

# Collect server files, excluding the main and server loop files
file(GLOB_RECURSE SERVER_FILES ${CMAKE_CURRENT_SOURCE_DIR}/../src/server/*.cpp)
list(REMOVE_ITEM SERVER_FILES ${CMAKE_CURRENT_SOURCE_DIR}/../src/server/main.cpp
				${CMAKE_CURRENT_SOURCE_DIR}/../src/server/server.cpp
				)

# Collect test files
file(GLOB_RECURSE TESTS_FILES ${CMAKE_CURRENT_SOURCE_DIR}/unit/*.cpp)

# Add the executable for testing
add_executable(test_server_executable ${TESTS_FILES} ${SERVER_FILES})

set_target_properties(test_server_executable PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
)

# Include directories for Google Test
target_include_directories(test_server_executable PUBLIC
    ${gtest_SOURCE_DIR}/include
    ${gmock_SOURCE_DIR}/include
)

if(COVERAGE)
    message("Coverage enabled")

    find_program(LCOV_PATH lcov)
    if(NOT LCOV_PATH)
        message(FATAL_ERROR "lcov not found! Aborting...")
    endif()

    find_program(GCOV_PATH gcov)
    if(NOT GCOV_PATH)
        message(FATAL_ERROR "gcov not found! Aborting...")
    endif()

    find_program(GENHTML_PATH genhtml)
    if(NOT GENHTML_PATH)
        message(FATAL_ERROR "genhtml not found! Aborting...")
    endif()
endif()

# Link necessary libraries
target_link_libraries(test_server_executable
    gtest_main
    gmock_main
    EmergencyLib
    CriticalLib
    SocketWrapper
    rocksDBWrapper
    rocksdb
    cannyEdge
    z
    OpenMP::OpenMP_CXX
    nlohmann_json::nlohmann_json
    gcov
)

include(GoogleTest)
enable_testing()

# Add test
add_test(NAME test_${PROJECT_NAME} COMMAND test_server_executable)

# Custom target for coverage
if(COVERAGE)
    add_custom_target(coverage
        COMMAND ${LCOV_PATH} --capture --directory . --output-file coverage.info
        COMMAND ${LCOV_PATH} --remove coverage.info '/usr/*' '*/external/*' '*/test/*' --output-file coverage_filtered.info
        COMMAND ${GENHTML_PATH} coverage_filtered.info --output-directory coverage
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "Generating code coverage report"
    )
endif()
