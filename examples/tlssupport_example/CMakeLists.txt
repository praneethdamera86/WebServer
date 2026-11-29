cmake_minimum_required(VERSION 3.22)
project(tlssupport_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Network)

set(SDK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../sdk)

add_executable(tlssupport_example main.cpp)

target_include_directories(tlssupport_example PRIVATE ${SDK_DIR}/include/TlsSupport)
target_link_directories(tlssupport_example PRIVATE ${SDK_DIR}/lib)

# TlsSupport logs through Logger internally, so consumers link it too.
target_link_libraries(tlssupport_example PRIVATE TlsSupport Logger Qt6::Core Qt6::Network)
