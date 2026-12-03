//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/capy/task.hpp>
#include <boost/core/lightweight_test.hpp>

#include <cstdint>
#include <ostream>
#include <string>
#include <tuple>
#include <vector>

#include "nativepg/request.hpp"
#include "nativepg/responses/into.hpp"
#include "nativepg/row_traits.hpp"
#include "test_utils/co_connection_utils.hpp"
#include "test_utils/corosio_utils.hpp"
#include "test_utils/test_range_eq.hpp"

// Test that specializing row_traits manually can be used with into().

namespace capy = boost::capy;
using namespace nativepg;
using namespace nativepg::test;

namespace {

//
// A plain row
//
struct normal_row
{
    std::int32_t i;
    std::string s;
    double d;

    constexpr friend bool operator==(const normal_row& lhs, const normal_row& rhs) = default;

    friend std::ostream& operator<<(std::ostream& os, const normal_row& v)
    {
        return os << "{.i = " << v.i << ", .s = " << v.s << ", .d = " << v.d << "}";
    }
};

}  // namespace

template <>
struct nativepg::row_traits<normal_row>
{
    // Not in the same order as the query fields or the C++ member order
    static constexpr auto members = std::tuple{
        member_descriptor<&normal_row::s>("s"),
        member_descriptor<&normal_row::i>("i"),
        member_descriptor<&normal_row::d>("d"),
    };
};

namespace {

capy::task<> test_normal_row()
{
    // Setup
    auto conn = co_await establish_connection();

    // The DB returns the columns as (d, s, i)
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

//
// Inheritance works. We can use descriptors with pointers to the base class.
//
struct base_row
{
    std::int32_t base_i;

    friend constexpr bool operator==(const base_row& lhs, const base_row& rhs) = default;
};

struct derived_row : base_row
{
    std::string derived_s;

    friend constexpr bool operator==(const derived_row& lhs, const derived_row& rhs) = default;

    friend std::ostream& operator<<(std::ostream& os, const derived_row& v)
    {
        return os << "{.base_i = " << v.base_i << ", .derived_s = " << v.derived_s << "}";
    }
};

}  // namespace

template <>
struct nativepg::row_traits<derived_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&derived_row::derived_s>("derived_s"),
        member_descriptor<&base_row::base_i>("base_i"),
    };
};

namespace {

capy::task<> test_inherited_fields()
{
    // Setup
    auto conn = co_await establish_connection();

    request req;
    req.add_query("SELECT 7 AS base_i, 'xyz'::text AS derived_s");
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

//
// An empty row. Not a usual case, but can arise in template code
//
struct empty_row
{
};

}  // namespace

template <>
struct nativepg::row_traits<empty_row>
{
    static constexpr std::tuple<> members{};
};

namespace {

capy::task<> test_empty_row()
{
    // Setup
    auto conn = co_await establish_connection();

    // Excess fields are ignored
    request req;
    req.add_query("SELECT 42");
    std::vector<empty_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    BOOST_TEST_EQ(rows.size(), 1u);
}

//
// The names a specialization declares are Postgres names, and need not be
// valid C++ identifiers
//
struct renamed_row
{
    std::int32_t id;
    double total;
    std::string label;

    friend constexpr bool operator==(const renamed_row& lhs, const renamed_row& rhs) = default;

    friend std::ostream& operator<<(std::ostream& os, const renamed_row& v)
    {
        return os << "{.id = " << v.id << ", .total = " << v.total << ", .label = " << v.label << "}";
    }
};

}  // namespace

template <>
struct nativepg::row_traits<renamed_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&renamed_row::id>("user id"),
        member_descriptor<&renamed_row::total>("total amount"),
        member_descriptor<&renamed_row::label>("Label?"),
    };
};

namespace {

capy::task<> test_names_dont_match_members()
{
    // Setup
    auto conn = co_await establish_connection();

    request req;
    req.add_query(R"(SELECT 'hello'::text AS "Label?", 1.5::float8 AS "total amount", 9 AS "user id")");
    std::vector<renamed_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    const std::vector<renamed_row> expected{
        {.id = 9, .total = 1.5, .label = "hello"}
    };
    test_range_eq(rows, expected);
}

}  // namespace

int main()
{
    run_coroutine_test(test_normal_row());
    run_coroutine_test(test_inherited_fields());
    run_coroutine_test(test_empty_row());
    run_coroutine_test(test_names_dont_match_members());

    return boost::report_errors();
}
