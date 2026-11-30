cmake_minimum_required(VERSION 3.18)
project(titan-hwm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Compiler flags ────────────────────────────────────────────────────────────
add_compile_options(-Wall -Wextra -Wpedantic -Wno-unused-parameter)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-O2)
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -O0)
endif()

# ── Include directories ───────────────────────────────────────────────────────
include_directories(${CMAKE_SOURCE_DIR})

# ── Source files ─────────────────────────────────────────────────────────────
set(CORE_SRC
    # Phase 0+1: Protected Domain + Core Types
    core/protected_registry.cpp

    # Phase 2: Process Ownership Graph
    workload/ownership_graph.cpp

    # v3.10: cross-root workload dependency graph
    workload/dependency_graph.cpp

    # Phase 3: FusionClassifier (ported from v2)
    classifier/fusion_classifier.cpp

    # Phase 4: Execution Detector
    classifier/execution_detector.cpp

    # Phase 5: WorkloadState Machine
    workload/workload_manager.cpp

    # Phase 6: Policy Engine
    policy/policy_engine.cpp

    # Phase 7: cgroup Controller
    enforcement/cgroup_controller.cpp

    # Phase 8: Workspace Monitor + Governor
    ipc/workspace_monitor.cpp

    # Phase 9: Enforcement Plane
    enforcement/enforcement_plane.cpp

    # Phase 10: Reclaim Engine
    policy/reclaim_engine.cpp

    # Phase 11: Pressure Level Engine
    resources/pressure_level.cpp

    # v3.11: I/O pressure awareness (weight-only by default)
    resources/io_pressure.cpp

    # Phase 13: Telemetry publisher (system monitor sidecar)
    ipc/telemetry_publisher.cpp

    # Phase 14: Command server (titan-hwm CLI control channel)
    ipc/command_server.cpp
)

# ── Static library (all phases) ──────────────────────────────────────────────
add_library(thm_core STATIC ${CORE_SRC})
target_include_directories(thm_core PUBLIC ${CMAKE_SOURCE_DIR})

# ── Main daemon executable (Phase 12) ────────────────────────────────────────
add_executable(titan-hwm-daemon daemon/daemon.cpp)
set_target_properties(titan-hwm-daemon PROPERTIES OUTPUT_NAME "titan-hwm-daemon")
target_link_libraries(titan-hwm-daemon PRIVATE thm_core pthread)
# Keep the resident set small: statically linked C++ runtime pulls in only the
# code actually used instead of mapping ~1.4 MB of libstdc++ text/rodata.
target_link_options(titan-hwm-daemon PRIVATE -static-libstdc++ -static-libgcc)

# ── CLI executable (Phase 14) ────────────────────────────────────────────────
add_executable(titan-hwm-cli cli/titan_hwm_cli.cpp)
set_target_properties(titan-hwm-cli PROPERTIES OUTPUT_NAME "titan-hwm")
target_link_libraries(titan-hwm-cli PRIVATE thm_core pthread)

# ── Test Suite Executable ───────────────────────────────────────────────────
enable_testing()
add_executable(thm_test_runner tests/test_runner.cpp)
target_link_libraries(thm_test_runner PRIVATE thm_core pthread)
add_test(NAME thm_os_tests COMMAND thm_test_runner)

# ── Pure C++20 FYP Empirical Benchmark Harness ──────────────────────────────
add_executable(bench_cpu_headroom benchmarks/bench_cpu_headroom.cpp)
set_target_properties(bench_cpu_headroom PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
target_link_libraries(bench_cpu_headroom PRIVATE thm_core pthread)


# ── Install targets ──────────────────────────────────────────────────────────
install(TARGETS titan-hwm-daemon RUNTIME DESTINATION /usr/local/bin)
install(TARGETS titan-hwm-cli RUNTIME DESTINATION /usr/local/bin)
install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/bench_cpu_headroom
        DESTINATION /usr/local/bin
        RENAME titan-cpu-bench)
install(FILES archtitan.slice titan-hwm.service
        DESTINATION lib/systemd/system
        COMPONENT systemd)
