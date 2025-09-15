cmake_minimum_required(VERSION 3.12)
project(http_server C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_compile_definitions(PLATFORM_LINUX)
    set(PLATFORM_SRC platform/platform_linux.c)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    add_compile_definitions(PLATFORM_WINDOWS)
    set(PLATFORM_SRC platform/platform_windows.c)
else()
    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()

message(STATUS "Building for platform: ${CMAKE_SYSTEM_NAME}")

set(SOURCES
        src/main.c
        src/http_server.c
        ${PLATFORM_SRC}
)

add_executable(http_server ${SOURCES})

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(http_server pthread)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_link_libraries(http_server ws2_32)
endif()

file(COPY static/ DESTINATION ${CMAKE_BINARY_DIR}/static)

set_target_properties(http_server PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
)
