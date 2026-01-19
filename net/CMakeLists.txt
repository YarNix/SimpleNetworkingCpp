cmake_minimum_required(VERSION "3.13.4")


project(net CXX)
file(GLOB PROJECT_SOURCE_LIST "src/*.cpp")
add_library(net SHARED ${PROJECT_SOURCE_LIST})
set_target_properties(net PROPERTIES PREFIX "")
set_target_properties(net PROPERTIES OUTPUT_NAME "ynx-net")
set_target_properties(net PROPERTIES CXX_STANDARD "20")
target_include_directories(net PUBLIC "include")
target_include_directories(net PRIVATE "../logger")
if(${CMAKE_HOST_WIN32})
    target_link_libraries(net "ws2_32.lib")
endif()