//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/capy/ex/run_async.hpp>
#include <boost/capy/task.hpp>
#include <boost/corosio/io_context.hpp>

#include <iostream>
#include <tuple>

#include "nativepg/co_connection.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/responses/into.hpp"
#include "nativepg/row_traits.hpp"

using namespace nativepg;
namespace capy = boost::capy;
namespace corosio = boost::corosio;

// A C++ type representing a row in a SQL query
struct myrow
{
    std::string first_field;
    std::int32_t second_field;
};

// You need to specify some metadata for the row to be usable by the library.
// You can do this by using C++26 reflection or Boost.Describe, or by
// manually specializing this trait. With trait specialization, you can
// customize field mappings.
template <>
struct nativepg::row_traits<myrow>
{
    // Fields must be matched by name, rather than by position
    inline static constexpr auto map_by = mapping_mode::by_name;

    inline static constexpr auto members = std::tuple{
        // Database field named 'f1' will be mapped to 'first_field'
        nativepg::member_descriptor<&myrow::first_field>{"f1"},

        // Database field named 'f3' will be mapped to 'second_field'
        nativepg::member_descriptor<&myrow::second_field>{"f3"},
    };
};

static void print_err(const char* prefix, std::error_code err, const diagnostics& diag)
{
    std::cout << prefix << ": " << err << ": " << err.message();
    if (!diag.message().empty())
        std::cout << ": " << diag.message();
    std::cout << '\n';
}

static capy::task<> co_main()
{
    // Create a connection
    co_connection conn{co_await capy::this_coro::executor};
    diagnostics diag;

    // Connect
    if (auto [ec] = co_await conn.connect(
            {.hostname = "localhost", .username = "postgres", .password = "secret", .database = "postgres"},
            &diag
        );
        ec)
    {
        print_err("Error connecting", ec, diag);
        co_return;
    }
    std::cout << "Startup complete\n";

    // Compose our request
    request req;
    req.add_query("SELECT * FROM myt WHERE f1 <> 'abc'");

    // Structures to parse the response into
    std::vector<myrow> vec;

    if (auto [ec] = co_await conn.exec(req, into(vec), &diag); ec)
    {
        print_err("Error executing", ec, diag);
        co_return;
    }

    for (const auto& r : vec)
        std::cout << "Got row: " << r.first_field << ", " << r.second_field << std::endl;

    // Orderly close the connection.
    // May report a failure if the server is gone.
    // The connection is closed anyway in that case.
    if (auto [ec] = co_await conn.shutdown(); ec)
    {
        print_err("Error during shutdown", ec, {});
        co_return;
    }
}

int main()
{
    // The I/O context, required for all I/O operations
    corosio::io_context ctx;

    // Schedules the main coroutine for execution
    capy::run_async(
        ctx.get_executor(),
        []() {
           // Runs when the main coroutine finishes normally
           std::cout << "Done\n";
        },
        [](std::exception_ptr exc) {
            // Runs when the main coroutine finishes with an exception
            try {
               std::rethrow_exception(exc);
            } catch (const std::exception& e) {
               std::cerr << "Error: " << e.what() << std::endl;
            }
            exit(1);
        }
    )(co_main());

    // Executes all pending work, including the main coroutine
    ctx.run();
}
