cmake_minimum_required(VERSION 3.6)
project(consteval_algos CXX)
set(CMAKE_CXX_STANDARD 23)

add_executable(astar      ${CMAKE_CURRENT_SOURCE_DIR}/astar.cpp)
add_executable(fibonacci  ${CMAKE_CURRENT_SOURCE_DIR}/fibonacci.cpp)
add_executable(modularinv ${CMAKE_CURRENT_SOURCE_DIR}/modularinv.cpp)

target_compile_options(astar PRIVATE -fconstexpr-ops-limit=9999999999)
