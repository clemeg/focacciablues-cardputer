cmake_minimum_required(VERSION 3.16)
project(cardputer_sim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Project root (parent of sim/)
set(PROJECT_ROOT ${CMAKE_SOURCE_DIR}/..)

# Find SDL2
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

# Mock headers take precedence over everything
include_directories(BEFORE ${CMAKE_SOURCE_DIR}/hal)

# Also include src/ for relative includes within firmware code
include_directories(${PROJECT_ROOT}/src)

# Firmware sources we reuse as-is (display, UI, SOS, protocol)
set(FW_REUSE_SOURCES
    ${PROJECT_ROOT}/src/display/display_manager.cpp
    ${PROJECT_ROOT}/src/ui/ui_manager.cpp
    ${PROJECT_ROOT}/src/ui/screen_dashboard.cpp
    ${PROJECT_ROOT}/src/ui/screen_lora.cpp
    ${PROJECT_ROOT}/src/ui/screen_map.cpp
    ${PROJECT_ROOT}/src/ui/screen_satellites.cpp
    ${PROJECT_ROOT}/src/ui/screen_settings.cpp
    ${PROJECT_ROOT}/src/ui/screen_sos.cpp
    ${PROJECT_ROOT}/src/ui/screen_elevation.cpp
    ${PROJECT_ROOT}/src/ui/screen_help.cpp
    ${PROJECT_ROOT}/src/ui/screen_waypoint.cpp
    ${PROJECT_ROOT}/src/ui/screen_tracks.cpp
    ${PROJECT_ROOT}/src/sos/sos_manager.cpp
    ${PROJECT_ROOT}/src/lora/lora_protocol.cpp
    ${PROJECT_ROOT}/src/lora/lora_manager.cpp
    ${PROJECT_ROOT}/src/storage/storage_manager.cpp
)

# Simulator-specific sources (replace hardware-coupled modules)
set(SIM_SOURCES
    ${CMAKE_SOURCE_DIR}/main.cpp
    ${CMAKE_SOURCE_DIR}/sdl_backend.cpp
    ${CMAKE_SOURCE_DIR}/gps_sim.cpp
)

add_executable(cardputer_sim
    ${SIM_SOURCES}
    ${FW_REUSE_SOURCES}
)

target_include_directories(cardputer_sim PRIVATE
    ${SDL2_INCLUDE_DIRS}
)

target_compile_options(cardputer_sim PRIVATE
    ${SDL2_CFLAGS_OTHER}
    -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers
)

target_link_directories(cardputer_sim PRIVATE
    ${SDL2_LIBRARY_DIRS}
)

target_link_libraries(cardputer_sim
    ${SDL2_LIBRARIES}
)

message(STATUS "SDL2 include: ${SDL2_INCLUDE_DIRS}")
message(STATUS "SDL2 libs: ${SDL2_LIBRARIES}")
