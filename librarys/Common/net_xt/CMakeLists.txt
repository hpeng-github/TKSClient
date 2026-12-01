cmake_minimum_required(VERSION 3.20)
project(tkn_net_xt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Boost 1.80 REQUIRED)
find_package(ZLIB REQUIRED)
find_package(zstd REQUIRED)
find_package(lz4 REQUIRED)

add_library(tkn_net_xt SHARED
    core/XtPackageFramer.cpp
    core/XtPackageCodec.cpp
    rpc/XtRpcFuture.cpp
    rpc/XtRpcDispatcher.cpp
    rpc/XtRpcSession.cpp
    XtProtocolHandler.cpp
)

target_include_directories(tkn_net_xt PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../net
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${Boost_INCLUDE_DIRS}
)

target_compile_definitions(tkn_net_xt PRIVATE TRANS_EXPORT_NET_XT)
target_compile_features(tkn_net_xt PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(tkn_net_xt PRIVATE /utf-8 /Zc:__cplusplus /permissive-)
endif()

# Link against net library, zlib, zstd, lz4
target_link_libraries(tkn_net_xt PUBLIC tkn_net ZLIB::ZLIB zstd::zstd lz4::lz4)

if(WIN32)
    target_link_libraries(tkn_net_xt PUBLIC ws2_32)
endif()
