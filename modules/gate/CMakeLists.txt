
########################################################################################
file(GLOB_RECURSE SRC src/*)
qt_add_executable(gate ${SRC})
set_target_properties(gate PROPERTIES
    AUTOMOC On
    QT_ANDROID_MIN_SDK_VERSION 24
    QT_ANDROID_TARGET_SDK_VERSION 35
)

set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/ca.crt PROPERTIES QT_RESOURCE_ALIAS etc/ca.crt)
set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/client.crt PROPERTIES QT_RESOURCE_ALIAS etc/client.crt)
set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/client.key PROPERTIES QT_RESOURCE_ALIAS etc/client.key)
set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/client.pswd PROPERTIES QT_RESOURCE_ALIAS etc/client.pswd)
set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/dh2048.pem PROPERTIES QT_RESOURCE_ALIAS etc/dh2048.pem)

qt_add_qml_module(gate
    URI org.nmgw.gate
    VERSION 1.0
    NO_RESOURCE_TARGET_PATH
    QML_FILES
        src/gate/gui.qml
    RESOURCES
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/ca.crt
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.crt
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.key
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.pswd
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/dh2048.pem
)
target_link_libraries(gate PRIVATE common logger asio2 Qt6::Quick)
add_openssl_libraries(gate)
collect_bin(gate)

########################################################################################
set(SRC_CLI
    src/main.cpp
    src/gate/rvzClient.hpp
    src/gate/rvzClient.cpp
    src/gate/socks5/server.hpp
    src/gate/socks5/server.cpp
)
qt_add_executable(gate-cli ${SRC_CLI})
set_target_properties(gate-cli PROPERTIES
    AUTOMOC On
    QT_ANDROID_MIN_SDK_VERSION 24
    QT_ANDROID_TARGET_SDK_VERSION 35
)

qt_add_resources(gate-cli ssl
    FILES
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/ca.crt
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.crt
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.key
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.pswd
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/dh2048.pem
)
target_link_libraries(gate-cli PRIVATE common logger asio2 Qt6::Core)
add_openssl_libraries(gate-cli)
collect_bin(gate-cli)
