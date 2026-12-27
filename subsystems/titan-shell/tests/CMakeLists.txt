cmake_minimum_required(VERSION 3.16)
project(titan-panel-tests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Quick Concurrent Test)
set(SPOTLIGHT ../../titan-spotlight/src)
set(HUD ../../titan-workspace-hud/src)
add_executable(panel-tests panels.cpp
    ${HUD}/hyprlandcontroller.cpp ${SPOTLIGHT}/spotlightcontroller.cpp
    ${SPOTLIGHT}/appindexer.cpp ${SPOTLIGHT}/calculator.cpp
    ${SPOTLIGHT}/clipboard.cpp ${SPOTLIGHT}/fileindexer.cpp)
target_include_directories(panel-tests PRIVATE ../src ${SPOTLIGHT} ${HUD})
target_link_libraries(panel-tests PRIVATE Qt6::Quick Qt6::Concurrent Qt6::Test)
enable_testing()
add_test(NAME panels COMMAND panel-tests WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../../..)
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../airootfs)
set_tests_properties(panels PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_QUICK_BACKEND=software;QML_IMPORT_PATH=${ROOT}/usr/lib/qt6/qml;LD_LIBRARY_PATH=${ROOT}/usr/lib")
