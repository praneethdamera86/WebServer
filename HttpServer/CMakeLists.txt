find_package(Qt6 REQUIRED COMPONENTS Core Network)

add_library(HttpServer STATIC
    src/HttpRequest.cpp
    src/HttpResponse.cpp
    src/StaticFileHandler.cpp
    src/Router.cpp
    src/HttpConnection.cpp
    src/WebServerEngine.cpp
    include/HttpRequest.h
    include/HttpResponse.h
    include/StaticFileHandler.h
    include/Router.h
    include/HttpConnection.h
    include/WebServerEngine.h
    include/HttpsListener.h
    include/HttpServerOptions.h
)

target_link_libraries(HttpServer
    PUBLIC Qt6::Core Qt6::Network
    PRIVATE Logger
)

target_include_directories(HttpServer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(HttpServer PRIVATE ${CMAKE_SOURCE_DIR}/Logger/include)

install(TARGETS HttpServer ARCHIVE DESTINATION lib)
install(FILES
    include/HttpRequest.h
    include/HttpResponse.h
    include/StaticFileHandler.h
    include/Router.h
    include/HttpConnection.h
    include/WebServerEngine.h
    include/HttpsListener.h
    include/HttpServerOptions.h
    DESTINATION include/HttpServer)
