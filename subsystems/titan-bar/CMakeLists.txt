cmake_minimum_required(VERSION 3.20)
project(titan-bar VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBSYSTEMD REQUIRED IMPORTED_TARGET libsystemd)
find_package(nlohmann_json REQUIRED)

add_library(titan_bar_core STATIC
    src/common.cpp
    src/dbus_mpris.cpp
    src/bar_formatter.cpp
    src/git_hud.cpp
    src/cava_monitor.cpp
)

target_include_directories(titan_bar_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(titan_bar_core PUBLIC
    PkgConfig::LIBSYSTEMD
    nlohmann_json::nlohmann_json
)

target_compile_options(titan_bar_core PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)

set(TITAN_BAR_EXES
    titan-bar-daemon:src/bar_daemon_main.cpp
    titan-git-hud:src/git_hud_main.cpp
    titan-cava:src/cava_main.cpp
)

foreach(entry ${TITAN_BAR_EXES})
    string(REPLACE ":" ";" pair ${entry})
    list(GET pair 0 target)
    list(GET pair 1 src)
    add_executable(${target} ${src})
    target_link_libraries(${target} PRIVATE titan_bar_core)
    target_compile_options(${target} PRIVATE
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Release>:-O2>
    )
    install(TARGETS ${target} RUNTIME DESTINATION /usr/local/bin)
endforeach()

enable_testing()
add_executable(test_titan_bar
    tests/test_titan_bar.cpp
)
target_link_libraries(test_titan_bar PRIVATE titan_bar_core)
target_compile_options(test_titan_bar PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)
add_test(NAME titan_bar_suite COMMAND test_titan_bar)
