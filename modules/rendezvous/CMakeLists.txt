
########################################################################################
file(GLOB_RECURSE HDR include/*)
file(GLOB_RECURSE SRC src/*)
add_executable(rendezvous ${HDR} ${SRC})
target_include_directories(rendezvous PRIVATE include)
target_link_libraries(rendezvous PRIVATE common logger asio2 pthread)
add_openssl_libraries(rendezvous)
collect_bin(rendezvous)
