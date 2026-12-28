cmake_minimum_required(VERSION 3.16)
project(titan-notification-tests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Qml DBus Network Widgets Test)
find_package(LayerShellQt REQUIRED)
find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
set(SHELL_DIR ../../titan-shell)
add_executable(notification-tests notifications.cpp ../src/notificationmodel.cpp ../src/notificationserver.cpp
    ${SHELL_DIR}/src/shellcontroller.cpp ${SHELL_DIR}/resources.qrc)
target_include_directories(notification-tests PRIVATE ../src ${SHELL_DIR}/src)
target_link_libraries(notification-tests PRIVATE Qt6::Quick Qt6::DBus Qt6::Test LayerShellQt::Interface)
enable_testing()
add_test(NAME notifications COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:notification-tests>
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../../..)
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../airootfs)
set_tests_properties(notifications PROPERTIES TIMEOUT 60 ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_QUICK_BACKEND=software;QML_IMPORT_PATH=${ROOT}/usr/lib/qt6/qml;LD_LIBRARY_PATH=${ROOT}/usr/lib")

add_executable(polling-tests polling.cpp
    ../src/audiocontroller.cpp
    ../src/bluetoothcontroller.cpp
    ../src/controlcentercontroller.cpp
    ../src/mpriscontroller.cpp
    ../src/networkcontroller.cpp
    ../src/nightlightcontroller.cpp
    ../src/notificationmodel.cpp
    ../src/notificationserver.cpp
    ../src/systemcontroller.cpp
    ../resources.qrc)
target_include_directories(polling-tests PRIVATE ../src)
target_link_libraries(polling-tests PRIVATE
    Qt6::Core Qt6::Gui Qt6::Quick Qt6::Qml Qt6::DBus Qt6::Network Qt6::Widgets Qt6::Test
    LayerShellQt::Interface)
add_test(NAME polling COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:polling-tests>
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../../..)
set_tests_properties(polling PROPERTIES TIMEOUT 60 ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_QUICK_BACKEND=software;QML_IMPORT_PATH=${ROOT}/usr/lib/qt6/qml;LD_LIBRARY_PATH=${ROOT}/usr/lib")
