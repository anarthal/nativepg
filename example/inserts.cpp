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
    std::int32_t price,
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

    // tag::request[]
    // Compose our request. An INSERT is no different to another query.
    request req;
    req.add_query(
        "INSERT INTO products (short_name, price, descr) VALUES ($1, $2, $3)",
        product_name,
        price,
        product_descr
    );
    // end::request[]

    // tag::exec[]
    // Execute the query. We don't expect rows, so we use the check() handler.
    if (auto [ec] = co_await conn.exec(req, check(), &diag); ec)
    {
        print_err("Error executing", ec, diag);
        co_return {ec};
    }
    // end::exec[]

    // Done!
    co_return std::error_code();
}

// tag::main[]
int main(int argc, char** argv)
{
    // The product to insert is passed in the command line.
    // The description is optional: if omitted, we insert a NULL.
    if (argc != 3 && argc != 4)
    {
        std::cerr << "Usage: " << argv[0] << " <product-name> <price-in-cents> [product-description]\n";
        return EXIT_FAILURE;
    }
    std::string_view product_name = argv[1];
    const auto price = static_cast<std::int32_t>(std::stoi(argv[2]));
    std::optional<std::string_view> product_descr;
    if (argc == 4)
        product_descr = argv[3];

    // The I/O context, required for all I/O operations
    corosio::io_context ctx;

    // Schedules the main coroutine for execution
    int exit_code = EXIT_FAILURE;
    capy::run_async(ctx.get_executor(), [&exit_code](std::error_code ec) {
        exit_code = ec ? EXIT_FAILURE : EXIT_SUCCESS;
    })(co_main(product_name, price, product_descr));

    // Executes all pending work, including the main coroutine
    ctx.run();

    return exit_code;
}
// end::main[]
