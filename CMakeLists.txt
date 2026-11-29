cmake_minimum_required(VERSION 3.22)
project(WebServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

add_subdirectory(Logger)
add_subdirectory(DbManager)
add_subdirectory(TlsSupport)
add_subdirectory(HttpServer)
add_subdirectory(FtpServer)
add_subdirectory(App)

