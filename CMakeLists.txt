cmake_minimum_required(VERSION 3.16)
project(BadDiskRaid VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Options
option(BUILD_TESTS "Build Google Test unit tests" ON)
option(BUILD_GUI "Build Qt GUI application" ON)
option(BUILD_SERVICE "Build FUSE service" ON)

# Find common dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(FUSE3 IMPORTED_TARGET fuse3)

# Add subdirectories
add_subdirectory(src/BadDiskRaidLib)

if(BUILD_SERVICE)
    add_subdirectory(src/BadDiskRaidService)
endif()

if(BUILD_GUI)
    add_subdirectory(src/QBadDiskRaid)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(src/GTestBadDiskRaid)
endif()
