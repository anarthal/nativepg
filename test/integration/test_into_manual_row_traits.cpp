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

namespace capy = boost::capy;
using namespace nativepg::test;

//
// The types used by this test live in nativepg::test_into_manual_row_traits, so
// that each row_traits specialization can be written next to the type it
// describes: an explicit specialization must be declared in a namespace
// enclosing the primary template. The comparison and streaming operators are
// written by hand rather than derived from row_traits, so that a wrong member
// in a specialization can't make both the parse and the check agree.
//

namespace nativepg {
namespace test_into_manual_row_traits {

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

inline bool operator==(const normal_row& lhs, const normal_row& rhs)
{
    return lhs.i == rhs.i && lhs.s == rhs.s && lhs.d == rhs.d;
}

inline std::ostream& operator<<(std::ostream& os, const normal_row& v)
{
    return os << "{.i = " << v.i << ", .s = " << v.s << ", .d = " << v.d << "}";
}

}  // namespace test_into_manual_row_traits

template <>
struct row_traits<test_into_manual_row_traits::normal_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&test_into_manual_row_traits::normal_row::i>("i"),
        member_descriptor<&test_into_manual_row_traits::normal_row::s>("s"),
        member_descriptor<&test_into_manual_row_traits::normal_row::d>("d"),
    };
};

namespace test_into_manual_row_traits {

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
// A row that inherits part of its fields. The descriptor for the inherited
// field is a pointer to a member of the base class
//

struct base_row
{
    std::int32_t base_i;
};

struct derived_row : base_row
{
    std::string derived_s;
};

inline bool operator==(const derived_row& lhs, const derived_row& rhs)
{
    return lhs.base_i == rhs.base_i && lhs.derived_s == rhs.derived_s;
}

inline std::ostream& operator<<(std::ostream& os, const derived_row& v)
{
    return os << "{.base_i = " << v.base_i << ", .derived_s = " << v.derived_s << "}";
}

}  // namespace test_into_manual_row_traits

// Unlike Boost.Describe, which always lists inherited members first,
// a manual specialization may list them in any order
template <>
struct row_traits<test_into_manual_row_traits::derived_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&test_into_manual_row_traits::derived_row::derived_s>("derived_s"),
        member_descriptor<&test_into_manual_row_traits::base_row::base_i>("base_i"),
    };
};

namespace test_into_manual_row_traits {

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
    test_range_eq(rows, std::vector<derived_row>{{{.base_i = 7}, "xyz"}});
}

//
// A row with no fields at all. The resultset carries no columns,
// and we get one (empty) row per row the DB sends
//

struct empty_row
{
};

}  // namespace test_into_manual_row_traits

template <>
struct row_traits<test_into_manual_row_traits::empty_row>
{
    static constexpr std::tuple<> members{};
};

namespace test_into_manual_row_traits {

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

//
// The names a specialization declares are Postgres names, and need not be
// valid C++ identifiers, let alone match the names of the members they map to
//

struct renamed_row
{
    std::int32_t id;
    double total;
    std::string label;
};

inline bool operator==(const renamed_row& lhs, const renamed_row& rhs)
{
    return lhs.id == rhs.id && lhs.total == rhs.total && lhs.label == rhs.label;
}

inline std::ostream& operator<<(std::ostream& os, const renamed_row& v)
{
    return os << "{.id = " << v.id << ", .total = " << v.total << ", .label = " << v.label << "}";
}

}  // namespace test_into_manual_row_traits

template <>
struct row_traits<test_into_manual_row_traits::renamed_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&test_into_manual_row_traits::renamed_row::id>("user id"),
        member_descriptor<&test_into_manual_row_traits::renamed_row::total>("total amount"),
        member_descriptor<&test_into_manual_row_traits::renamed_row::label>("Label?"),
    };
};

namespace test_into_manual_row_traits {

capy::task<> test_names_dont_match_members()
{
    // Setup
    auto conn = co_await establish_connection();

    // Quoted identifiers, so the DB keeps the spaces and the case.
    // None of these is a valid C++ identifier
    request req;
    req.add_query(
        R"(SELECT 'hello'::text AS "Label?", 1.5::float8 AS "total amount", 9 AS "user id")"
    );
    std::vector<renamed_row> rows;

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    test_range_eq(rows, std::vector<renamed_row>{{.id = 9, .total = 1.5, .label = "hello"}});
}

}  // namespace test_into_manual_row_traits
}  // namespace nativepg

int main()
{
    using namespace nativepg::test_into_manual_row_traits;

    run_coroutine_test(test_normal_row());
    run_coroutine_test(test_inherited_fields());
    run_coroutine_test(test_empty_row());
    run_coroutine_test(test_names_dont_match_members());

    return boost::report_errors();
}
