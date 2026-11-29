# CMakeLists.txt - builds against the installed SDK (../../sdk), exactly as
# an external application would: only -I<sdk>/include and -L<sdk>/lib are
# used, never the WebServer source tree directly.
cmake_minimum_required(VERSION 3.22)
project(logger_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core)

set(SDK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../sdk)

add_executable(logger_example main.cpp)

target_include_directories(logger_example PRIVATE ${SDK_DIR}/include/Logger)
target_link_directories(logger_example PRIVATE ${SDK_DIR}/lib)
target_link_libraries(logger_example PRIVATE Logger Qt6::Core)
