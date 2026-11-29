cmake_minimum_required(VERSION 3.22)
project(ftpserver_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Network Sql)
find_package(PkgConfig REQUIRED)
pkg_check_modules(ARGON2 REQUIRED libargon2)

set(SDK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../sdk)

add_executable(ftpserver_example main.cpp)

target_include_directories(ftpserver_example PRIVATE
    ${SDK_DIR}/include/FtpServer
    ${SDK_DIR}/include/DbManager
)
target_link_directories(ftpserver_example PRIVATE ${SDK_DIR}/lib ${ARGON2_LIBRARY_DIRS})

# FtpServer depends on HttpServer (path-jail reuse) and Logger; DbManager
# depends on Logger and Argon2. All are link-time requirements a consumer
# must supply - the SDK guide lists these per-library.
target_link_libraries(ftpserver_example PRIVATE
    FtpServer HttpServer DbManager Logger
    Qt6::Core Qt6::Network Qt6::Sql ${ARGON2_LIBRARIES}
)
