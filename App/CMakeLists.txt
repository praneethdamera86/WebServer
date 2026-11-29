find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick Network Sql)

add_executable(WebServerApp
    src/main.cpp
    src/WebServerController.cpp
    src/FtpController.cpp
    src/UserListModel.cpp
    include/WebServerController.h
    include/FtpController.h
    include/UserListModel.h
    resources.qrc
)

target_include_directories(WebServerApp PRIVATE
    ${CMAKE_SOURCE_DIR}/App/include
    ${CMAKE_SOURCE_DIR}/Logger/include
    ${CMAKE_SOURCE_DIR}/DbManager/include
    ${CMAKE_SOURCE_DIR}/HttpServer/include
    ${CMAKE_SOURCE_DIR}/FtpServer/include
    ${CMAKE_SOURCE_DIR}/TlsSupport/include
)

target_link_libraries(WebServerApp
    PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Network Qt6::Sql
    PRIVATE Logger
    PRIVATE DbManager
    PRIVATE HttpServer
    PRIVATE FtpServer
    PRIVATE TlsSupport
)
