#
# Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
#
# Distributed under the Boost Software License, Version 1.0. (See accompanying
# file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
#

cmake_minimum_required(VERSION 3.10..4.3)
project(nativepg LANGUAGES CXX VERSION 0.1.0)

find_package(boost_headers REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(boost_corosio REQUIRED)

# Library
add_library(nativepg
    # Internal functions
    src/nativepg_internal/base64.cpp
    src/nativepg_internal/openssl_error.cpp

    # External API
    src/error.cpp
    src/connection_state.cpp
    src/parse_encoding.cpp
    src/messages.cpp
    src/startup_fsm.cpp
    src/scram_sha256_fsm.cpp
    src/read_response_fsm.cpp
    src/exec_fsm.cpp
    src/connect_fsm.cpp
    src/request.cpp
    src/responses.cpp
    src/sqlstate.cpp
    src/escape.cpp

    # I/O API
    src/connection.cpp
    src/connection_pool.cpp
)
target_link_libraries(nativepg PUBLIC Boost::headers OpenSSL::SSL OpenSSL::Crypto Boost::corosio)
target_include_directories(nativepg PUBLIC include)
target_include_directories(nativepg PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Tests
include(CTest)
if (BUILD_TESTING)
    add_subdirectory(test)
    add_subdirectory(example) # Build the examples to prevent code rotting
    add_subdirectory(bench) # same
endif()
