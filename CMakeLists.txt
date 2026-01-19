cmake_minimum_required(VERSION "3.13.4")

add_subdirectory("net" ${CMAKE_BUILD_TYPE})
include_directories("net")

include_directories("logger")

project(server CXX)
add_executable(server "server.cpp")
target_link_libraries(server PRIVATE net)
set_target_properties(server PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BUILD_TYPE})

project(client CXX)
add_executable(client "client.cpp")
target_link_libraries(client PRIVATE net)
set_target_properties(client PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BUILD_TYPE})

set(CMAKE_SKIP_INSTALL_RULES ON)
set(CMAKE_SKIP_PACKAGE_RULES ON)