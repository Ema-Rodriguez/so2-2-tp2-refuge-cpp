cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

# Define a project
project(
    "CriticalLib"
    VERSION 2.0.0
    DESCRIPTION "Critical actions lib"
    LANGUAGES CXX
)

# Define the C++ standard
set(CMAKE_CXX_STANDARD 20)

# Define the include directories
include_directories(include)
include_directories(../emergency/include)

# Define the sources
# Uses file function eventhough it includes all .c files
file(GLOB_RECURSE SOURCES "src/*.cpp")

# Define compiler flags
set(CMAKE_C_FLAGS "-Wall -Wextra -Wpedantic -Werror")

# Add libraries and define if they are STATIC, SHARED or MODULE
add_library(${PROJECT_NAME} STATIC ${SOURCES})

# Link with libraries
target_link_libraries(${PROJECT_NAME} PUBLIC nlohmann_json::nlohmann_json EmergencyLib)
