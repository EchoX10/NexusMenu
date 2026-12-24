cmake_minimum_required(VERSION 3.18.1)
project("NexusMenu")
add_library(NexusMenu SHARED native-lib.cpp)
target_link_libraries(NexusMenu log)
