find_package(Qt6 REQUIRED COMPONENTS Core Network)

add_library(FtpServer STATIC
    src/FtpDataChannel.cpp
    src/FtpSession.cpp
    src/FtpServerEngine.cpp
    include/FtpDataChannel.h
    include/FtpSession.h
    include/FtpServerEngine.h
    include/SslCapableTcpServer.h
    include/FtpServerOptions.h
)

target_link_libraries(FtpServer
    PUBLIC Qt6::Core Qt6::Network
    PRIVATE Logger
    PRIVATE HttpServer  # reuses StaticFileHandler::resolveSafePath for the FTP directory jail
)

target_include_directories(FtpServer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(FtpServer PRIVATE
    ${CMAKE_SOURCE_DIR}/Logger/include
    ${CMAKE_SOURCE_DIR}/HttpServer/include
)

install(TARGETS FtpServer ARCHIVE DESTINATION lib)
install(FILES
    include/FtpDataChannel.h
    include/FtpSession.h
    include/FtpServerEngine.h
    include/SslCapableTcpServer.h
    include/FtpServerOptions.h
    DESTINATION include/FtpServer)
