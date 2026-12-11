cmake_minimum_required(VERSION 3.16)
project(BadDiskRaidService VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find FUSE3
find_package(PkgConfig REQUIRED)
pkg_check_modules(FUSE3 REQUIRED fuse3)

# Service sources
set(SERVICE_SOURCES
    src/main.cpp
    src/service.cpp
    src/fuseops.cpp
    src/tcpserver.cpp
)

set(SERVICE_HEADERS
    include/service.h
    include/fuseops.h
    include/tcpserver.h
)

# Create executable
add_executable(BadDiskRaidService ${SERVICE_SOURCES} ${SERVICE_HEADERS})

target_include_directories(BadDiskRaidService
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${FUSE3_INCLUDE_DIRS}
)

target_link_libraries(BadDiskRaidService
    PRIVATE
        BadDiskRaidLib
        ${FUSE3_LIBRARIES}
        pthread
)

target_compile_options(BadDiskRaidService
    PRIVATE
        ${FUSE3_CFLAGS_OTHER}
        -DFUSE_USE_VERSION=35
)

# Install
install(TARGETS BadDiskRaidService
    RUNTIME DESTINATION bin
)

# Systemd service file
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/baddiskraid.service.in
    ${CMAKE_CURRENT_BINARY_DIR}/baddiskraid.service
    @ONLY
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/baddiskraid.service
    DESTINATION lib/systemd/system
)
