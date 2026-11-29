find_package(Qt6 REQUIRED COMPONENTS Core Sql)
find_package(PkgConfig REQUIRED)
pkg_check_modules(ARGON2 REQUIRED libargon2)

add_library(DbManager STATIC
    src/DbManager.cpp
    include/DbManager.h
)

target_link_libraries(DbManager
    PRIVATE Qt6::Core Qt6::Sql
    PRIVATE Logger
    PRIVATE ${ARGON2_LIBRARIES}
)

target_include_directories(DbManager PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(DbManager PRIVATE ${CMAKE_SOURCE_DIR}/Logger/include ${ARGON2_INCLUDE_DIRS})
target_link_directories(DbManager PRIVATE ${ARGON2_LIBRARY_DIRS})

install(TARGETS DbManager ARCHIVE DESTINATION lib)
install(FILES include/DbManager.h DESTINATION include/DbManager)
