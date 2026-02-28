cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(
  "HPCPP"
  VERSION 1.0.0
  DESCRIPTION "High Performance C++"
  LANGUAGES C CXX
)

include(CTest)
enable_testing()

# Config options
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMake" ${CMAKE_MODULE_PATH})
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(WITH_BENCHMARK_TOOLS OFF)
set(WITH_TOOLS OFF)
set(WITH_TESTS OFF)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_EXE_LINKER_FLAGS}")
set(CMAKE_CXX_FLAGS_DEBUG "-g --coverage -fsanitize=address,leak,undefined -fno-omit-frame-pointer -fprofile-arcs -ftest-coverage -frtti") # we erased the -g flag

include(FetchContent)

set(NLOHMANN_JSON_GIT_URL "https://github.com/nlohmann/json.git")
set(CPP_HTTPLIB_GIT_URL "https://github.com/yhirose/cpp-httplib.git")
set(OPENCV_GIT_URL "https://github.com/opencv/opencv.git")
set(GDAL_GIT_URL "https://github.com/OSGeo/gdal.git")
set(ROCKSDB_GIT_URL "https://github.com/facebook/rocksdb.git")

# Fetch dependencias
FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY ${NLOHMANN_JSON_GIT_URL}
  GIT_TAG v3.11.2
)

FetchContent_Declare(
  cpp_httplib
  GIT_REPOSITORY ${CPP_HTTPLIB_GIT_URL}
  GIT_TAG v0.15.3
)

# Include Google Test and Google Mock
set(GTEST_GIT_URL "https://github.com/google/googletest.git")
FetchContent_Declare(
  googletest
  GIT_REPOSITORY ${GTEST_GIT_URL}
  GIT_TAG release-1.12.0
)

FetchContent_Declare(
  libbcrypt
  GIT_REPOSITORY https://github.com/rg3/libbcrypt.git
  GIT_TAG 8aa32ad94ebe06b76853b0767c910c9fbf7ccef4
)

FetchContent_MakeAvailable(googletest)
FetchContent_MakeAvailable(nlohmann_json)
FetchContent_MakeAvailable(cpp_httplib)
FetchContent_MakeAvailable(libbcrypt)
set(BCRYPT_SOURCES ${libbcrypt_SOURCE_DIR}/bcrypt.c ${libbcrypt_SOURCE_DIR}/crypt_blowfish/crypt_blowfish.c ${libbcrypt_SOURCE_DIR}/crypt_blowfish/crypt_gensalt.c ${libbcrypt_SOURCE_DIR}/crypt_blowfish/wrapper.c)
add_library(bcrypt STATIC ${BCRYPT_SOURCES})
target_include_directories(bcrypt PUBLIC ${libbcrypt_SOURCE_DIR} ${libbcrypt_SOURCE_DIR}/crypt_blowfish)

find_library(ROCKSDB_LIBRARY rocksdb)
if(ROCKSDB_LIBRARY)
    message(STATUS "RocksDB found using find_library")
    find_path(ROCKSDB_INCLUDE_DIR rocksdb/db.h)
    include_directories(${ROCKSDB_INCLUDE_DIR})
    set(ROCKSDB_LIB RocksDB::rocksdb)
endif()

# OpenMP
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    set(OPENMP_LIB OpenMP::OpenMP_CXX)
else()
    message(FATAL_ERROR "OpenMP not found")
endif()

# ZLIB
find_package(ZLIB)
if(ZLIB_FOUND)
    set(ZLIB_LIB ZLIB::ZLIB)
else()
    message(FATAL_ERROR "ZLIB not found")
endif()

# GDAL
find_package(GDAL)
if (GDAL_FOUND)
    message(STATUS "GDAL found in the system")
    set(GDAL_LIB GDAL::GDAL)
    include_directories(${GDAL_INCLUDE_DIRS})
else()
    message(STATUS "GDAL not found in the system, fetching from GitHub")
    FetchContent_Declare(
            gdal
            GIT_REPOSITORY ${GDAL_GIT_URL}
            GIT_TAG v3.3.0
    )
    FetchContent_MakeAvailable(gdal)
    set(GDAL_DIR ${gdal_SOURCE_DIR})
endif()

# CPP_HTTPLIB
if (cpp_httplib_POPULATED)
	include_directories(${cpp_httplib_SOURCE_DIR})
else()
	message(FATAL_ERROR "cpp_httplib not found")
endif()

# SQLite3 and Ulfius for Client
find_package(SQLite3 REQUIRED)


include_directories(include)
include_directories(${CMAKE_SOURCE_DIR}/lib/emergency/include)
include_directories(${CMAKE_SOURCE_DIR}/lib/critical/include)
include_directories(${CMAKE_SOURCE_DIR}/lib/cppSocket/include)
include_directories(${CMAKE_SOURCE_DIR}/lib/rocksDbWrapper/include)
include_directories(${CMAKE_SOURCE_DIR}/lib/cannyEdgeFilter/include)

add_subdirectory(lib/emergency)
add_subdirectory(lib/critical)
add_subdirectory(lib/rocksDbWrapper)
add_subdirectory(lib/cppSocket)
add_subdirectory(lib/cannyEdgeFilter)

# -------------------------------------------------------------------
# Server
file(GLOB_RECURSE SERVER_SOURCES "src/server/*.cpp")
add_executable(Server ${SERVER_SOURCES})

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
	target_compile_options(Server PRIVATE -g -O0 -Wall -Wextra -pedantic)
else()
    target_compile_options(Server PRIVATE -O3)
endif()

target_link_libraries(Server
    SocketWrapper
    nlohmann_json::nlohmann_json
    rocksDBWrapper
    EmergencyLib
    CriticalLib
    cannyEdge
    z
    OpenMP::OpenMP_CXX
)

# Client
file(GLOB_RECURSE CLIENT_SOURCES "src/client/*.cpp")
add_executable(Client ${CLIENT_SOURCES})
target_include_directories(Client PRIVATE ${libbcrypt_SOURCE_DIR})

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
	target_compile_options(Client PRIVATE -g -O0 -Wall -Wextra -pedantic)
else()
    target_compile_options(Client PRIVATE -O3)
endif()

target_link_libraries(Client
    SocketWrapper
    nlohmann_json::nlohmann_json
    SQLite::SQLite3
    bcrypt
    z
)

if (TESTS EQUAL 1 OR COVERAGE EQUAL 1)
    add_subdirectory(tests)
endif()
