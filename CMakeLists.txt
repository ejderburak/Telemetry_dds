cmake_minimum_required(VERSION 3.16)

project(Telemetry_dds LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OpenSSL
set(OPENSSL_ROOT_DIR "C:/Program Files/OpenSSL-Win64")
set(OPENSSL_INCLUDE_DIR "C:/Program Files/OpenSSL-Win64/include")


find_package(fastcdr REQUIRED)
find_package(fastrtps REQUIRED)

# Publisher executable
add_executable(Telemetry_dds
    TelemetryPublisher.cpp
    idl/Telemetry.cxx
    idl/TelemetryPubSubTypes.cxx
)

target_include_directories(Telemetry_dds
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/idl
        ${OPENSSL_INCLUDE_DIR}
)

target_link_libraries(Telemetry_dds
    PRIVATE
        fastrtps
        fastcdr
        OpenSSL::SSL
        OpenSSL::Crypto
)

include(GNUInstallDirs)

install(TARGETS Telemetry_dds
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)