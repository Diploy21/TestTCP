cmake_minimum_required(VERSION 3.0)

project(testProjTCP VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)


set(HEADERS
    src/Connections/ConnectionServer.h
    src/Connections/TCP/TCPServer.h
    src/Connections/Interfaces/IConnection.h
    )

set(SOURCES
    src/main.cpp
    src/Connections/ConnectionServer.cpp
    src/Connections/TCP/TCPServer.cpp
    src/Connections/Interfaces/IConnection.cpp
    )

add_executable(${PROJECT_NAME}
    ${HEADERS}
    ${SOURCES}
    )

target_include_directories(${PROJECT_NAME}
    PRIVATE src)
