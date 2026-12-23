cmake_minimum_required(VERSION 3.16)
project(TestTargets)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../.." "${CMAKE_CURRENT_BINARY_DIR}/ge")

include("${CMAKE_CURRENT_SOURCE_DIR}/test_targets.cmake")
