cmake_minimum_required(VERSION 3.16)
project(GTestBadDiskRaid VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find or fetch Google Test
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Test sources
set(TEST_SOURCES
    test_main.cpp
    test_badblockmap.cpp
    test_raidengine.cpp
    test_tcpprotocol.cpp
)

# Create test executable
add_executable(GTestBadDiskRaid ${TEST_SOURCES})

target_link_libraries(GTestBadDiskRaid
    PRIVATE
        BadDiskRaidLib
        GTest::gtest
        GTest::gtest_main
        pthread
)

# Register tests with CTest
include(GoogleTest)
gtest_discover_tests(GTestBadDiskRaid)
