#
# Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
#
# Distributed under the Boost Software License, Version 1.0. (See accompanying
# file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
#

# TODO: we should link against the optional Boost libraries in these examples

find_package(boost_json REQUIRED)
find_package(boost_asio REQUIRED)

add_executable(nativepg_example_tutorial tutorial.cpp)
target_link_libraries(nativepg_example_tutorial PRIVATE nativepg)

add_executable(nativepg_example_queries_with_params queries_with_params.cpp)
target_link_libraries(nativepg_example_queries_with_params PRIVATE nativepg)

add_executable(nativepg_example_select_nulls select_nulls.cpp)
target_link_libraries(nativepg_example_select_nulls PRIVATE nativepg)

add_executable(nativepg_example_struct_row_type struct_row_type.cpp)
target_link_libraries(nativepg_example_struct_row_type PRIVATE nativepg)

add_executable(nativepg_example_inserts inserts.cpp)
target_link_libraries(nativepg_example_inserts PRIVATE nativepg)

add_executable(nativepg_example nativepg.cpp)
target_link_libraries(nativepg_example PRIVATE nativepg)

add_executable(nativepg_base_example types/base.cpp)
target_link_libraries(nativepg_base_example PRIVATE nativepg)

add_executable(nativepg_nullable_example types/nullable.cpp)
target_link_libraries(nativepg_nullable_example PRIVATE nativepg)

add_executable(nativepg_numeric_example types/numeric.cpp)
target_link_libraries(nativepg_numeric_example PRIVATE nativepg)

add_executable(nativepg_decimal_example types/decimal.cpp)
target_link_libraries(nativepg_decimal_example PRIVATE nativepg)

add_executable(nativepg_datetime_example types/datetime.cpp)
target_link_libraries(nativepg_datetime_example PRIVATE nativepg)

add_executable(nativepg_json_example types/json.cpp)
target_link_libraries(nativepg_json_example PRIVATE nativepg Boost::json)

add_executable(nativepg_connection_pool connection_pool.cpp)
target_link_libraries(nativepg_connection_pool PRIVATE nativepg)

add_executable(nativepg_example_connection_pool_multiplexed connection_pool_multiplexed.cpp)
target_link_libraries(nativepg_example_connection_pool_multiplexed PRIVATE nativepg)

add_executable(nativepg_prepared_statements prepared_statements.cpp)
target_link_libraries(nativepg_prepared_statements PRIVATE nativepg)

add_executable(nativepg_listen_message_bus listen_message_bus.cpp)
target_link_libraries(nativepg_listen_message_bus PRIVATE nativepg)

add_executable(nativepg_listen_cache listen_cache.cpp)
target_link_libraries(nativepg_listen_cache PRIVATE nativepg Boost::json)

add_executable(nativepg_copy_out copy_out.cpp)
target_link_libraries(nativepg_copy_out PRIVATE nativepg)

add_executable(nativepg_copy_out_low_level copy_out_low_level.cpp)
target_link_libraries(nativepg_copy_out_low_level PRIVATE nativepg)

add_executable(nativepg_copy_in copy_in.cpp)
target_link_libraries(nativepg_copy_in PRIVATE nativepg)

add_executable(nativepg_copy_in_low_level copy_in_low_level.cpp)
target_link_libraries(nativepg_copy_in_low_level PRIVATE nativepg)

add_executable(nativepg_execute_max_rows execute_max_rows.cpp)
target_link_libraries(nativepg_execute_max_rows PRIVATE nativepg)

add_executable(nativepg_update_affected_rows update_affected_rows.cpp)
target_link_libraries(nativepg_update_affected_rows PRIVATE nativepg)

add_executable(nativepg_resultsets resultsets.cpp)
target_link_libraries(nativepg_resultsets PRIVATE nativepg)

add_executable(nativepg_row_traits row_traits.cpp)
target_link_libraries(nativepg_row_traits PRIVATE nativepg)

add_executable(nativepg_example_asio asio.cpp)
target_link_libraries(nativepg_example_asio PRIVATE nativepg Boost::asio)
