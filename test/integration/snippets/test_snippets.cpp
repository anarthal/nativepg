//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/capy/task.hpp>
#include <boost/core/lightweight_test.hpp>

#include <cstdint>
#include <tuple>
#include <vector>

#include "nativepg/request.hpp"
#include "nativepg/responses/into.hpp"
#include "test_utils/connection_utils.hpp"
#include "test_utils/corosio_utils.hpp"

// Snippets that appear in the docs but don't belong to any example program.
// They live here so they get compiled and run, rather than rotting in the .adoc files.

namespace capy = boost::capy;
using namespace nativepg;
using namespace nativepg::test;

namespace {

// struct-row-type.adoc: tuples are a good fit for queries with few, unnamed fields
capy::task<> test_count_products()
{
    // Setup
    auto conn = co_await establish_connection();

    // Creates a temporary table mimicking the products table in the
    // board game store database (see example/db_setup.sql), and populates it
    // TODO: get rid of this once we load db_setup.sql
    request req_setup;
    req_setup.add_query(
        "CREATE TEMPORARY TABLE products ("
        "    id SERIAL PRIMARY KEY,"
        "    short_name VARCHAR(100) NOT NULL,"
        "    descr TEXT,"
        "    price INT NOT NULL"
        ")"
    );
    req_setup.add_query(
        "INSERT INTO products (short_name, descr, price) VALUES "
        "    ('Catan', 'A board game for two to four players', 4000),"
        "    ('Seven Wonders', NULL, 5500)"
    );
    if (!co_await checked_exec(conn, req_setup))
        co_return;

    request req;

    // tag::count-products[]
    req.add_query("SELECT COUNT(*) FROM products");
    std::vector<std::tuple<std::int64_t>> rows;
    // end::count-products[]

    // Execute
    if (!co_await checked_exec(conn, req, into(rows)))
        co_return;

    // Check
    BOOST_TEST_EQ(rows.size(), 1u);
    BOOST_TEST_EQ(std::get<0>(rows.at(0)), std::int64_t(2));
}

}  // namespace

int main()
{
    run_coroutine_test(test_count_products());

    return boost::report_errors();
}
