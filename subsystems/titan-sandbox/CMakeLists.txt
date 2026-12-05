cmake_minimum_required(VERSION 3.18)
project(titan-sandboxd VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type")

find_package(PkgConfig REQUIRED)
pkg_check_modules(SECCOMP REQUIRED libseccomp)

find_library(CAP_LIB cap REQUIRED)
find_path(CAP_INCLUDE sys/capability.h REQUIRED)

add_executable(titan-sandboxd
    src/titan-sandboxd.cpp
)

target_compile_options(titan-sandboxd PRIVATE
    -Wall -Wextra -Wpedantic -O2
    ${SECCOMP_CFLAGS_OTHER}
)

target_include_directories(titan-sandboxd PRIVATE
    ${SECCOMP_INCLUDE_DIRS}
    ${CAP_INCLUDE}
)

target_link_libraries(titan-sandboxd PRIVATE
    ${SECCOMP_LIBRARIES}
    ${CAP_LIB}
)

install(TARGETS titan-sandboxd RUNTIME DESTINATION /usr/local/bin)
