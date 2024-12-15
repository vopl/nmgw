
########################################################################################
include_directories(include)
file(GLOB_RECURSE HDR include/*)
file(GLOB_RECURSE SRC src/*)
qt_add_executable(entry ${HDR} ${SRC})
set_target_properties(entry PROPERTIES
    AUTOMOC On
    QT_ANDROID_MIN_SDK_VERSION 24
    QT_ANDROID_TARGET_SDK_VERSION 28
)

set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/ca.crt PROPERTIES QT_RESOURCE_ALIAS etc/ca.crt)
set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/client.crt PROPERTIES QT_RESOURCE_ALIAS etc/client.crt)
set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/client.key PROPERTIES QT_RESOURCE_ALIAS etc/client.key)
set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/client.pswd PROPERTIES QT_RESOURCE_ALIAS etc/client.pswd)
set_source_files_properties(${CMAKE_SOURCE_DIR}/../nmgw-etc/dh2048.pem PROPERTIES QT_RESOURCE_ALIAS etc/dh2048.pem)

qt_add_qml_module(entry
    URI org.nmgw.entry
    VERSION 1.0
    NO_RESOURCE_TARGET_PATH
    QML_FILES
        src/entry/gui.qml
    RESOURCES
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/ca.crt
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.crt
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.key
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/client.pswd
        ${CMAKE_SOURCE_DIR}/../nmgw-etc/dh2048.pem
)
target_link_libraries(entry PRIVATE common logger asio2 Qt6::Quick)
add_openssl_libraries(entry)
collect_bin(entry)
