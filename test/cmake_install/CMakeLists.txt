#
# Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
#
# Distributed under the Boost Software License, Version 1.0. (See accompanying
# file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
#

# A standalone project that consumes an installed nativepg via find_package

cmake_minimum_required(VERSION 3.23..4.3)
project(nativepg_cmake_install_test LANGUAGES CXX)

find_package(nativepg REQUIRED)

add_executable(main main.cpp)
target_link_libraries(main PRIVATE nativepg::nativepg)

enable_testing()
add_test(NAME main COMMAND main)
