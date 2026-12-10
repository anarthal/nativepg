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

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

#include "nativepg/connection.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/responses/check.hpp"

using namespace nativepg;
namespace capy = boost::capy;
namespace corosio = boost::corosio;

// Prints an error message to std::cerr.
// For server-generated errors, diag contains details on what went wrong.
static void print_err(std::string_view prefix, std::error_code err, const diagnostics& diag)
{
    std::cerr << prefix << ": " << err << ": " << err.message();
    if (!diag.message().empty())
        std::cerr << ": " << diag.message();
    std::cerr << '\n';
}

// Our main coroutine. Capy coroutines have a return type of capy::task<T>.
// When awaited, this coroutine returns a std::error_code.
static capy::task<std::error_code> co_main(
    std::string_view product_name,
    std::optional<std::string_view> product_descr
)
{
    // A connection needs an executor so it can build I/O objects internally, like sockets.
    // This line does not perform any I/O.
    connection conn{co_await capy::this_coro::executor};

    // Establish a connection to the server.
    diagnostics diag;  // will be populated in case of server error
    if (auto [ec] = co_await conn.connect(
            {
                .hostname = "localhost",
                .username = "postgres",
                .password = "secret",
                .database = "nativepg_orders",
            },
            &diag
        );
        ec)
    {
        print_err("Error connecting", ec, diag);
        co_return {ec};
    }

    // Compose our request. An INSERT is no different to another query.
    request req;
    req.add_query("INSERT INTO products (name, descr) VALUES ($1, $2)", product_name, product_descr);

    // Execute the query. We don't expect rows, so we use the check() handler.
    if (auto [ec] = co_await conn.exec(req, check(), &diag); ec)
    {
        print_err("Error executing", ec, diag);
        co_return {ec};
    }

    // Done!
    co_return std::error_code();
}

// tag::main[]
int main(int argc, char** argv)
{
    // The product to look up is passed in the command line
    if (argc != 2)
    {
        std::cerr << "Usage: " << argv[0] << " <product-id>\n";
        return EXIT_FAILURE;
    }
    const auto product_id = static_cast<std::int64_t>(std::stoll(argv[1]));

    // The I/O context, required for all I/O operations
    corosio::io_context ctx;

    // Schedules the main coroutine for execution
    int exit_code = EXIT_FAILURE;
    capy::run_async(ctx.get_executor(), [&exit_code](std::error_code ec) {
        exit_code = ec ? EXIT_FAILURE : EXIT_SUCCESS;
    })(co_main(product_id));

    // Executes all pending work, including the main coroutine
    ctx.run();

    return exit_code;
}
// end::main[]
