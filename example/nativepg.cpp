//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/asio/as_tuple.hpp>
#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/address_v4.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/this_coro.hpp>
#include <boost/describe/class.hpp>

#include <cstdint>
#include <exception>
#include <iostream>
#include <string_view>
#include <vector>

#include "nativepg/connection.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/request.hpp"
#include "nativepg/responses/check.hpp"
#include "nativepg/responses/into.hpp"
#include "nativepg/responses/response.hpp"

namespace asio = boost::asio;
using namespace nativepg;

struct myrow
{
    std::int32_t f3;
    std::string f1;
};
BOOST_DESCRIBE_STRUCT(myrow, (), (f3, f1))

static void print_err(const char* prefix, const extended_error& err)
{
    std::cout << prefix << err.code.message() << ": " << err.diag.message() << '\n';
}

static asio::awaitable<void> co_main()
{
    // Create a connection
    connection conn{co_await asio::this_coro::executor};

    // Connect
    co_await conn.async_connect(
        {.hostname = "localhost", .username = "postgres", .password = "secret", .database = "postgres"}
    );
    std::cout << "Startup complete\n";

    // [Optional] Load dynamic types into the connection's type registry
    if (auto [err_types] = co_await conn.async_load_dynamic_types(asio::as_tuple); err_types.code)
    {
        print_err("Error loading dynamic types!", err_types);
    }
    /*
    else
    {
        std::cout << "Dynamic types loaded\n";

        // Print the types in the registry
        for (const auto ti : *conn.ctx()->types())
        {
            std::cout << "Type: " << ti.schema_name << "." << ti.type_name << " (OID: " << ti.type_oid << ")\n";
        }
    }
    */

    // Compose our request
    request req = conn.make_request()
        .add_query("SELECT * FROM myt' WHERE f1 <> $1", "abc")
        .add_query("SELECT * FROM myt WHERE f1 <> 'abc'");

    // Structures to parse the response into
    std::vector<myrow> vec1, vec2;

    auto [err] = co_await conn.async_exec(req, response{into(vec1), into(vec2)}, asio::as_tuple);
    print_err("Operation result: ", err);

    for (const auto& r : vec1)
        std::cout << "Got row (1): " << r.f1 << ", " << r.f3 << std::endl;
    for (const auto& r : vec2)
        std::cout << "Got row (2): " << r.f1 << ", " << r.f3 << std::endl;

    request req2 = conn.make_request();
    req2.add_simple_query("SELECT 1");
    co_await conn.async_exec(req2, check());

    std::cout << "Done\n";
}

int main()
{
    asio::io_context ctx;

    asio::co_spawn(ctx, co_main(), [](std::exception_ptr exc) {
        if (exc)
            std::rethrow_exception(exc);
    });

    ctx.run();
}