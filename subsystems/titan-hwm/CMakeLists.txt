cmake_minimum_required(VERSION 3.20)
project(titan-hwm-waybar VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(nlohmann_json REQUIRED)

add_library(titan_hwm_waybar_core STATIC
    src/hwm_waybar.cpp
)

target_include_directories(titan_hwm_waybar_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(titan_hwm_waybar_core PUBLIC
    nlohmann_json::nlohmann_json
)

target_compile_options(titan_hwm_waybar_core PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)

add_executable(titan-hwm-waybar
    src/hwm_waybar_main.cpp
)

target_link_libraries(titan-hwm-waybar PRIVATE titan_hwm_waybar_core)
target_compile_options(titan-hwm-waybar PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)

install(TARGETS titan-hwm-waybar RUNTIME DESTINATION /usr/local/bin)

enable_testing()
add_executable(test_titan_hwm_waybar
    tests/test_hwm_waybar.cpp
)
target_link_libraries(test_titan_hwm_waybar PRIVATE titan_hwm_waybar_core)
target_compile_options(test_titan_hwm_waybar PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)
add_test(NAME titan_hwm_waybar_suite COMMAND test_titan_hwm_waybar)
