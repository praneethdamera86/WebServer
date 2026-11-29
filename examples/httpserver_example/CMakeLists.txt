cmake_minimum_required(VERSION 3.22)
project(httpserver_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Network)

set(SDK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../sdk)

add_executable(httpserver_example main.cpp)

target_include_directories(httpserver_example PRIVATE ${SDK_DIR}/include/HttpServer)
target_link_directories(httpserver_example PRIVATE ${SDK_DIR}/lib)

# HttpServer logs through Logger internally, so consumers link it too.
target_link_libraries(httpserver_example PRIVATE HttpServer Logger Qt6::Core Qt6::Network)
