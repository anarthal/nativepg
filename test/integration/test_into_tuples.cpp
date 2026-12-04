//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/capy/task.hpp>
#include <boost/core/lightweight_test.hpp>

#include <cstdint>
#include <string>
#include <system_error>
#include <tuple>
#include <vector>

#include "nativepg/client_errc.hpp"
#include "nativepg/request.hpp"
#include "nativepg/responses/into.hpp"
#include "test_utils/co_connection_utils.hpp"
#include "test_utils/corosio_utils.hpp"

// Test that std::tuple can be used with into().
// Unlike Boost.Describe rows, tuples are matched by position.
// The bulk of the tuple row_traits tests are in test_row_traits_tuples.cpp

namespace capy = boost::capy;
using namespace nativepg;
using namespace nativepg::test;

namespace {

using normal_row = std::tuple<std::int32_t, std::string, double>;

// Fields are matched by position, so the names the query uses are irrelevant
capy::task<> test_success()
{
    // Setup
    auto conn = co_await establish_connection();

    // The field names don't match the tuple elements in any way
    request req;
    req.add_query(
        "SELECT * FROM (VALUES (42, 'abc'::text, 1.5::float8), (10, 'def', 2.5)) AS t(zzz, yyy, xxx)"
    );
    std::vector<normal_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    if (!BOOST_TEST_EQ(rows.size(), 2u))
        co_return;
    BOOST_TEST_EQ(std::get<0>(rows[0]), 42);
    BOOST_TEST_EQ(std::get<1>(rows[0]), "abc");
    BOOST_TEST_EQ(std::get<2>(rows[0]), 1.5);
    BOOST_TEST_EQ(std::get<0>(rows[1]), 10);
    BOOST_TEST_EQ(std::get<1>(rows[1]), "def");
    BOOST_TEST_EQ(std::get<2>(rows[1]), 2.5);
}

// If the query returns more fields than the tuple has elements,
// the extra trailing fields are discarded
capy::task<> test_excess_fields_discarded()
{
    // Setup
    auto conn = co_await establish_connection();

    // The query returns 4 fields, but we only want the first two
    request req;
    req.add_query("SELECT 42, 'abc'::text, 1.5::float8, 'unused'::text");
    std::vector<std::tuple<std::int32_t, std::string>> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    if (!BOOST_TEST_EQ(rows.size(), 1u))
        co_return;
    BOOST_TEST_EQ(std::get<0>(rows[0]), 42);
    BOOST_TEST_EQ(std::get<1>(rows[0]), "abc");
}

// If the query returns less fields than the tuple has elements, it's an error
capy::task<> test_not_enough_fields()
{
    // Setup
    auto conn = co_await establish_connection();

    // The tuple has 3 elements, but the query only returns 2
    request req;
    req.add_query("SELECT 42, 'abc'::text");
    std::vector<normal_row> rows;

    // Execute
    auto [ec] = co_await conn.exec(req, into(rows));

    // Check
    BOOST_TEST_EQ(ec, std::error_code(client_errc::field_not_found));
    BOOST_TEST_EQ(rows.size(), 0u);

    // The error is detected client-side, so the connection is still usable
    co_await check_connection_usable(conn);
}

// If one of the fields has a type that is not compatible with the
// corresponding tuple element, we get an error while checking metadata
capy::task<> test_metadata_error()
{
    // Setup
    auto conn = co_await establish_connection();

    // The second field is a TEXT, but the tuple expects a double
    request req;
    req.add_query("SELECT 42, 'abc'::text, 1.5::float8");
    std::vector<std::tuple<std::int32_t, double, double>> rows;

    // Execute
    auto [ec] = co_await conn.exec(req, into(rows));

    // Check
    BOOST_TEST_EQ(ec, std::error_code(client_errc::incompatible_field_type));
    BOOST_TEST_EQ(rows.size(), 0u);

    // The error is detected client-side, so the connection is still usable
    co_await check_connection_usable(conn);
}

}  // namespace

int main()
{
    run_coroutine_test(test_success());
    run_coroutine_test(test_excess_fields_discarded());
    run_coroutine_test(test_not_enough_fields());
    run_coroutine_test(test_metadata_error());

    return boost::report_errors();
}
