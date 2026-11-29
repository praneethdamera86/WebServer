find_package(Qt6 REQUIRED COMPONENTS Core Network)

add_library(TlsSupport STATIC
    src/CertificateManager.cpp
    include/CertificateManager.h
)

target_link_libraries(TlsSupport
    PUBLIC Qt6::Core Qt6::Network
    PRIVATE Logger
)

target_include_directories(TlsSupport PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(TlsSupport PRIVATE ${CMAKE_SOURCE_DIR}/Logger/include)

install(TARGETS TlsSupport ARCHIVE DESTINATION lib)
install(FILES include/CertificateManager.h DESTINATION include/TlsSupport)
