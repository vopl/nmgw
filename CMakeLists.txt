cmake_minimum_required(VERSION 3.13)
project(nmgw VERSION 0.0.0)

if(WIN32)
    include_directories("C:/Qt/Tools/OpenSSLv3/Win_x64/include")
    link_libraries("-LC:/Qt/Tools/OpenSSLv3/Win_x64/lib -lws2_32 -lmswsock")
    include_directories("C:/dev/boost_1_88_0")
endif()

file(READ ${CMAKE_SOURCE_DIR}/../nmgw-etc/rendezvousHost RENDEZVOUS_HOST)
add_definitions(-DRENDEZVOUS_HOST="${RENDEZVOUS_HOST}")
file(READ ${CMAKE_SOURCE_DIR}/../nmgw-etc/rendezvousPort RENDEZVOUS_PORT)
add_definitions(-DRENDEZVOUS_PORT=${RENDEZVOUS_PORT})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

string(TOUPPER ${CMAKE_BUILD_TYPE} BUILD_TYPE_UC)
add_compile_definitions(-DBUILD_TYPE_${BUILD_TYPE_UC}=1)
list(APPEND CMAKE_BUILD_RPATH "\$ORIGIN" "\$ORIGIN/../lib")


########################################################################################
find_package(Qt6 6.4 COMPONENTS Core Quick REQUIRED)
# qt_policy(SET QTP0004 NEW)

########################################################################################
add_subdirectory(modules/asio2)
add_subdirectory(modules/logger)
add_subdirectory(modules/common)
include(modules/common/cmake/common.cmake)

add_subdirectory(modules/gate)
add_subdirectory(modules/entry)
if (NOT ANDROID)
    add_subdirectory(modules/rendezvous)
endif()
