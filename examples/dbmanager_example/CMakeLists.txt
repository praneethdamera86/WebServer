cmake_minimum_required(VERSION 3.22)
project(dbmanager_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Sql)
find_package(PkgConfig REQUIRED)
pkg_check_modules(ARGON2 REQUIRED libargon2)

set(SDK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../sdk)

add_executable(dbmanager_example main.cpp)

target_include_directories(dbmanager_example PRIVATE ${SDK_DIR}/include/DbManager)
target_link_directories(dbmanager_example PRIVATE ${SDK_DIR}/lib ${ARGON2_LIBRARY_DIRS})

# DbManager needs Argon2 (password hashing) and the Logger library it
# writes diagnostics through - both are link-time requirements of
# libDbManager.a itself, so consumers must supply them too.
target_link_libraries(dbmanager_example PRIVATE DbManager Logger Qt6::Core Qt6::Sql ${ARGON2_LIBRARIES})
