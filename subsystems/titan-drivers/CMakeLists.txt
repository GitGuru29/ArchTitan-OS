cmake_minimum_required(VERSION 3.20)
project(titan-drivers VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(titan_drivers_core STATIC
    src/util.cpp
    src/scanner.cpp
    src/driver_db.cpp
    src/applier.cpp
)

target_include_directories(titan_drivers_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(titan_drivers_core PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)

add_executable(titan-drivers
    src/main.cpp
)

target_link_libraries(titan-drivers PRIVATE titan_drivers_core)
target_compile_options(titan-drivers PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)

install(TARGETS titan-drivers RUNTIME DESTINATION bin)

enable_testing()
add_executable(test_titan_drivers
    tests/test_titan_drivers.cpp
)
target_link_libraries(test_titan_drivers PRIVATE titan_drivers_core)
add_test(NAME titan_drivers_suite COMMAND test_titan_drivers)

