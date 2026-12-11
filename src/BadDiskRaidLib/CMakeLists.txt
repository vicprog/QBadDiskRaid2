cmake_minimum_required(VERSION 3.16)
project(BadDiskRaidLib VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Library sources
set(LIB_SOURCES
    src/badblockmap.cpp
    src/raidengine.cpp
    src/tcpprotocol.cpp
)

set(LIB_HEADERS
    include/baddiskraid/badblockmap.h
    include/baddiskraid/raidengine.h
    include/baddiskraid/tcpprotocol.h
)

# Create static library
add_library(BadDiskRaidLib STATIC ${LIB_SOURCES} ${LIB_HEADERS})

target_include_directories(BadDiskRaidLib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(BadDiskRaidLib
    PRIVATE
        pthread
)

# Install
install(TARGETS BadDiskRaidLib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/baddiskraid
    DESTINATION include
)
