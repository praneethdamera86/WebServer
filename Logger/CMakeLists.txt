find_package(Qt6 REQUIRED COMPONENTS Core)

add_library(Logger STATIC
    src/Logger.cpp
    include/Logger.h
)

target_link_libraries(Logger PRIVATE Qt6::Core)
target_include_directories(Logger PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

install(TARGETS Logger ARCHIVE DESTINATION lib)
install(FILES include/Logger.h DESTINATION include/Logger)

#add_custom_command(TARGET Logger POST_BUILD
 #   COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:Logger> ${CMAKE_SOURCE_DIR}/App/libs/
#)
