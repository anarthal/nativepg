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

namespace capy = boost::capy;
using namespace nativepg;
using namespace nativepg::test;

namespace {

// Used by test_range_eq to compare and print the row types below.
// These are declarations, rather than a using-directive, so that ADL finds them
using boost::describe::operators::operator==;
using boost::describe::operators::operator<<;

//
// A plain row. The query returns the columns in an order that doesn't match
// the one in the C++ struct, so a positional mapping would get it wrong
//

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

    // The DB returns the columns as (d, s, i)
    request req;
    req.add_query(
        "SELECT * FROM (VALUES (1.5::float8, 'abc'::text, 42), (2.5, 'def', 10)) AS t(d, s, i)"
    );
    std::vector<normal_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    test_range_eq(
        rows,
        std::vector<normal_row>{
            {.i = 42, .s = "abc", .d = 1.5},
            {.i = 10, .s = "def", .d = 2.5},
        }
    );
}

//
// A row that inherits part of its fields. The inherited field is described by
// a pointer to a member of the base class, and is listed first
//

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
    test_range_eq(rows, std::vector<derived_row>{{{.base_i = 7}, "xyz"}});
}

//
// A row with no fields at all. The resultset carries no columns,
// and we get one (empty) row per row the DB sends
//

struct empty_row
{
};
BOOST_DESCRIBE_STRUCT(empty_row, (), ())

capy::task<> test_empty_row()
{
    // Setup
    auto conn = co_await establish_connection();

    // An empty target list is valid SQL, and yields a resultset with no columns
    request req;
    req.add_query("SELECT FROM (VALUES (1), (2)) AS t");
    std::vector<empty_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    BOOST_TEST_EQ(rows.size(), 2u);
}

}  // namespace

int main()
{
    run_coroutine_test(test_normal_row());
    run_coroutine_test(test_inherited_fields());
    run_coroutine_test(test_empty_row());

    return boost::report_errors();
}
