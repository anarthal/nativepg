//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/capy/task.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/describe/class.hpp>
#include <boost/describe/operators.hpp>

#include <cstdint>
#include <string>
#include <vector>

#include "nativepg/request.hpp"
#include "nativepg/responses/into.hpp"
#include "test_utils/co_connection_utils.hpp"
#include "test_utils/corosio_utils.hpp"
#include "test_utils/test_range_eq.hpp"

// Test that Boost.Describe can be used with into().
// Smoke tests, the bulk of Describe tests are in test_boost_describe.cpp

namespace capy = boost::capy;
using namespace nativepg;
using namespace nativepg::test;

namespace {

using boost::describe::operators::operator==;
using boost::describe::operators::operator<<;

// A plain row. Verifies that we return member names correctly
// and match by name.
struct normal_row
{
    std::int32_t i;
    std::string s;
    double d;
};
BOOST_DESCRIBE_STRUCT(normal_row, (), (i, s, d))

capy::task<> test_normal_row()
{
    // Setup
    auto conn = co_await establish_connection();

    // The DB returns the columns as (d, s, i), != than normal_row's member order
    request req;
    req.add_query("SELECT * FROM (VALUES (1.5::float8, 'abc'::text, 42), (2.5, 'def', 10)) AS t(d, s, i)");
    std::vector<normal_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    const std::vector<normal_row> expected{
        {.i = 42, .s = "abc", .d = 1.5},
        {.i = 10, .s = "def", .d = 2.5},
    };
    test_range_eq(rows, expected);
}

// Inheritance works fine
struct base_row
{
    std::int32_t base_i;
};
BOOST_DESCRIBE_STRUCT(base_row, (), (base_i))

struct derived_row : base_row
{
    std::string derived_s;
};
BOOST_DESCRIBE_STRUCT(derived_row, (base_row), (derived_s))

capy::task<> test_inherited_fields()
{
    // Setup
    auto conn = co_await establish_connection();

    // Again, the DB order doesn't match the C++ one
    request req;
    req.add_query("SELECT 'xyz'::text AS derived_s, 7 AS base_i");
    std::vector<derived_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    const std::vector<derived_row> expected{
        {{.base_i = 7}, "xyz"}
    };
    test_range_eq(rows, expected);
}

// Empty rows work. This is not usual, but could happen in template code
struct empty_row
{
};
BOOST_DESCRIBE_STRUCT(empty_row, (), ())

capy::task<> test_empty_row()
{
    // Setup
    auto conn = co_await establish_connection();

    // Unused fields are discarded
    request req;
    req.add_query("SELECT 42 AS i");
    std::vector<empty_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    BOOST_TEST_EQ(rows.size(), 1u);
}

}  // namespace

int main()
{
    run_coroutine_test(test_normal_row());
    run_coroutine_test(test_inherited_fields());
    run_coroutine_test(test_empty_row());

    return boost::report_errors();
}
