cmake_minimum_required(VERSION 3.20)
project(tkn_net LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find Boost (Asio is header-only, need system for io_context)
find_package(Boost 1.80 REQUIRED)

add_library(tkn_net SHARED
    platform/SocketOps.cpp
    core/IoContextPool.cpp
    core/TimerQueue.cpp
    transport/TcpSession.cpp
    transport/TcpServer.cpp
    transport/ConnectionPool.cpp
    NetFactory.cpp
)

target_include_directories(tkn_net PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..       # for stdafx_3rd.h, declspec_3rd.hpp
    ${Boost_INCLUDE_DIRS}
)

target_compile_definitions(tkn_net PRIVATE TRANS_EXPORT_NET)
target_compile_features(tkn_net PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(tkn_net PRIVATE /utf-8 /Zc:__cplusplus /permissive-)
endif()

# Cross-platform: link ws2_32 on Windows
if(WIN32)
    target_link_libraries(tkn_net PUBLIC ws2_32)
endif()

# Boost.Asio is header-only; no link needed unless using Boost.System
# (Asio uses Boost.System error codes)
if(NOT Boost_USE_STATIC_LIBS)
    target_link_libraries(tkn_net PUBLIC ${Boost_LIBRARIES})
endif()
