cmake_minimum_required(VERSION 3.16)
project(titan-shell VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Concurrent Gui Quick Qml DBus Network Widgets)
find_package(LayerShellQt REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED wayland-client)
find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)

set(PROTO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/protocols)
set(PROTO_BIN ${CMAKE_CURRENT_BINARY_DIR})
function(add_wayland_protocol name xml)
    add_custom_command(OUTPUT ${PROTO_BIN}/${name}-client-protocol.h
        COMMAND ${WAYLAND_SCANNER} client-header ${xml} ${PROTO_BIN}/${name}-client-protocol.h
        DEPENDS ${xml})
    add_custom_command(OUTPUT ${PROTO_BIN}/${name}-protocol.c
        COMMAND ${WAYLAND_SCANNER} private-code ${xml} ${PROTO_BIN}/${name}-protocol.c
        DEPENDS ${xml})
    set(PROTO_SRCS ${PROTO_SRCS} ${PROTO_BIN}/${name}-protocol.c ${PROTO_BIN}/${name}-client-protocol.h PARENT_SCOPE)
endfunction()

set(PROTO_SRCS "")
add_wayland_protocol(ext-foreign-toplevel-list-v1 ${PROTO_DIR}/ext-foreign-toplevel-list-v1.xml)
add_wayland_protocol(ext-image-capture-source-v1 ${PROTO_DIR}/ext-image-capture-source-v1.xml)
add_wayland_protocol(ext-image-copy-capture-v1 ${PROTO_DIR}/ext-image-copy-capture-v1.xml)

set(SHELL_SOURCES
    src/main.cpp
    src/shellipc.cpp
    src/shellcontroller.cpp
    src/toplevelcapture.cpp

    # Sysmon
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-sysmon/src/sysmoncontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-sysmon/src/gpumodel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-sysmon/src/thmstate.cpp

    # Spotlight
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/spotlightcontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/appindexer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/fileindexer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/calculator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/clipboard.cpp

    # QuickSettings
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/systemcontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/controlcentercontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/networkcontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/bluetoothcontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/audiocontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/nightlightcontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/notificationmodel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/notificationserver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/mpriscontroller.cpp

    # Menu
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-menu/src/menucontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-menu/src/menutree.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-menu/src/fuzzy.cpp

    # Workspace HUD
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-workspace-hud/src/hyprlandcontroller.cpp

    # Media HUD (embedded; reuse quicksettings MprisController, no duplicate IPC)
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-media-hud/src/mediaislandcontroller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-media-hud/src/audioprofilecontroller.cpp
)

set(SHELL_HEADERS
    src/shellipc.h
    src/shellcontroller.h
    src/appiconprovider.h
    src/toplevelcapture.h

    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-sysmon/src/sysmoncontroller.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-sysmon/src/gpumodel.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-sysmon/src/thmstate.hpp

    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/spotlightcontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/appindexer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/fileindexer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/calculator.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src/clipboard.h

    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/systemcontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/controlcentercontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/networkcontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/bluetoothcontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/audiocontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/nightlightcontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/notificationmodel.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/notificationserver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/mpriscontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src/statusquery.h

    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-menu/src/menucontroller.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-menu/src/menutree.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-menu/src/fuzzy.hpp

    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-workspace-hud/src/hyprlandcontroller.h

    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-media-hud/src/mediaislandcontroller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-media-hud/src/audioprofilecontroller.h
)

add_executable(titan-shell
    ${SHELL_SOURCES}
    ${SHELL_HEADERS}
    ${PROTO_SRCS}
    resources.qrc
)

target_include_directories(titan-shell PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
    src
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-sysmon/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-spotlight/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-quicksettings/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-menu/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-workspace-hud/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../titan-media-hud/src
)

target_link_libraries(titan-shell PRIVATE
    Qt6::Core
    Qt6::Concurrent
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::DBus
    Qt6::Network
    Qt6::Widgets
    LayerShellQt::Interface
    ${WAYLAND_CLIENT_LIBRARIES}
)
target_include_directories(titan-shell PRIVATE ${WAYLAND_CLIENT_INCLUDE_DIRS})

install(TARGETS titan-shell DESTINATION /usr/local/bin)
