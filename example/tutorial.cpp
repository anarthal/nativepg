//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/capy/ex/run_async.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>
#include <boost/corosio/io_context.hpp>

#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>

#include "nativepg/connection.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/responses/into.hpp"

using namespace nativepg;
namespace capy = boost::capy;
namespace corosio = boost::corosio;

static void print_err(std::string_view prefix, std::error_code err, const diagnostics& diag)
{
    std::cout << prefix << ": " << err << ": " << err.message();
    if (!diag.message().empty())
        std::cout << ": " << diag.message();
    std::cout << '\n';
}

static capy::task<std::error_code> co_main()
{
    // Create a connection
    connection conn{co_await capy::this_coro::executor};
    diagnostics diag;

    // Connect
    auto [ec] = co_await conn.connect(
        {.hostname = "localhost", .username = "postgres", .password = "secret", .database = "postgres"},
        &diag
    );
    if (ec)
    {
        print_err("Error connecting", ec, diag);
        co_return {ec};
    }
    std::cout << "Startup complete\n";

    // Compose our request
    request req;
    req.add_query("SELECT 'Hello world!'");

    // Structures to parse the response into
    std::vector<std::tuple<std::string>> rows;

    if (auto [ec] = co_await conn.exec(req, into(rows), &diag); ec)
    {
        print_err("Error executing", ec, diag);
        co_return {ec};
    }

    std::cout << std::get<0>(rows.at(0)) << std::endl;

    // Orderly close the connection.
    // May report a failure if the server is gone.
    // The connection is closed anyway in that case.
    static_cast<void>(co_await conn.shutdown());
    co_return {};
}

int main()
{
    // The I/O context, required for all I/O operations
    corosio::io_context ctx;

    // Schedules the main coroutine for execution
    int exit_code = EXIT_FAILURE;
    capy::run_async(ctx.get_executor(), [&exit_code](std::error_code ec) {
        exit_code = ec ? EXIT_FAILURE : EXIT_SUCCESS;
    })(co_main());

    // Executes all pending work, including the main coroutine
    ctx.run();

    return exit_code;
}
