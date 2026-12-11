cmake_minimum_required(VERSION 3.16)
project(QBadDiskRaid VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

# GUI sources
set(GUI_SOURCES
    src/main.cpp
    src/mainwindow.cpp
)

set(GUI_HEADERS
    include/mainwindow.h
)

# Create executable
add_executable(QBadDiskRaid ${GUI_SOURCES} ${GUI_HEADERS})

target_include_directories(QBadDiskRaid
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(QBadDiskRaid
    PRIVATE
        BadDiskRaidLib
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Network
)

# Install
install(TARGETS QBadDiskRaid
    RUNTIME DESTINATION bin
)
