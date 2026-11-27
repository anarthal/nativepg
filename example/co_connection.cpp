//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/capy/ex/run_async.hpp>
#include <boost/capy/task.hpp>
#include <boost/corosio/io_context.hpp>
#include <boost/describe/class.hpp>

#include <iostream>

#include "nativepg/co_connection.hpp"
#include "nativepg/context.hpp"
#include "nativepg/registries/types_registry.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/responses/check.hpp"
#include "nativepg/responses/error_into.hpp"
#include "nativepg/responses/into.hpp"
#include "nativepg/responses/response.hpp"

using namespace nativepg;
namespace capy = boost::capy;
namespace corosio = boost::corosio;

struct myrow
{
    std::string f1;
    std::int32_t f3;
};
BOOST_DESCRIBE_STRUCT(myrow, (), (f1, f3))

static void print_err(const char* prefix, std::error_code err, const diagnostics& diag)
{
    std::cout << prefix << ": " << err << ": " << err.message();
    if (!diag.message().empty())
        std::cout << ": " << diag.message();
    std::cout << '\n';
}

static void print_err(const char* prefix, const extended_error& err)
{
    print_err(prefix, err.code, err.diag);
}

static capy::task<> co_main()
{
    // Create a connection
    co_connection conn{co_await capy::this_coro::executor};
    diagnostics diag;

    // Connect
    auto [ec] = co_await conn.connect(
        {.hostname = "localhost", .username = "postgres", .password = "secret", .database = "postgres"},
        &diag
    );
    if (ec)
    {
        print_err("Error connecting", ec, diag);
        co_return;
    }
    std::cout << "Startup complete\n";

    auto [ec_types] = co_await conn.load_dynamic_types(&diag);
    if (ec_types)
    {
        print_err("Error loading dynamic types", ec_types, diag);
        co_return;
    }

    auto [ec_types2] = co_await conn.load_dynamic_types(&diag);
    if (ec_types2)
    {
        print_err("Error loading dynamic types second time", ec_types2, diag);
        co_return;
    }

    // Using types_registry::iterator to iterate over the loaded types
    for (const auto& t : (*conn.ctx().types()))
        std::cout << "Type: " << t.schema_name << "." << t.type_name << " (OID: " << t.type_oid << ")\n";
    std::cout << "Loading dynamic types complete\n";


    // Compose our request
    request req = conn.make_request()
        .add_query("INSERT INTO myt (f1, f3) VALUES ($1, $2)", "hehe", 42)
        .add_query("SELECT * FROM myt WHERE f1 <> 'abc'");

    // Structures to parse the response into
    std::vector<myrow> vec;
    extended_error err1, err2;

    auto [ec2] = co_await conn.exec(
        req,
        response{error_into(check_execute(), err1), error_into(into(vec), err2)},
        &diag
    );
    print_err("Operation result", ec2, diag);
    print_err("Q1 result", err1);
    print_err("Q2 result", err2);

    for (const auto& r : vec)
        std::cout << "Got row: " << r.f1 << ", " << r.f3 << std::endl;

    // Orderly close the connection.
    // May report a failure if the server is gone.
    // The connection is closed anyway in that case.
    if (auto [shutdown_ec] = co_await conn.shutdown(); shutdown_ec)
    {
        print_err("Error during shutdown", shutdown_ec, {});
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
