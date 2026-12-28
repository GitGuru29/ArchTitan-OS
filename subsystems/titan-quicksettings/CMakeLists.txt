cmake_minimum_required(VERSION 3.16)
project(titan-quicksettings VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
# Emit build/compile_commands.json so clangd/IDE can resolve Qt include paths
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Qml DBus Network Widgets)
find_package(LayerShellQt REQUIRED)

set(SOURCES
    src/main.cpp
    src/ipcserver.cpp
    src/systemcontroller.cpp
    src/controlcentercontroller.cpp
    src/networkcontroller.cpp
    src/bluetoothcontroller.cpp
    src/audiocontroller.cpp
    src/nightlightcontroller.cpp
    src/notificationmodel.cpp
    src/notificationserver.cpp
    src/mpriscontroller.cpp
)

set(HEADERS
    src/statusquery.h
    src/ipcserver.h
    src/systemcontroller.h
    src/controlcentercontroller.h
    src/networkcontroller.h
    src/bluetoothcontroller.h
    src/audiocontroller.h
    src/nightlightcontroller.h
    src/notificationmodel.h
    src/notificationserver.h
    src/mpriscontroller.h
)

set(RESOURCES
    resources.qrc
)

add_executable(titan-quicksettings
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

target_link_libraries(titan-quicksettings PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::DBus
    Qt6::Network
    Qt6::Widgets
    LayerShellQt::Interface
)

set_target_properties(titan-quicksettings PROPERTIES
    BUILD_RPATH "/usr/lib;${CMAKE_CURRENT_SOURCE_DIR}/../../airootfs/usr/lib;${CMAKE_CURRENT_SOURCE_DIR}/../../titan-ui/build"
    INSTALL_RPATH "/usr/lib;/usr/local/lib"
    BUILD_WITH_INSTALL_RPATH FALSE
)

install(TARGETS titan-quicksettings DESTINATION /usr/local/bin)
