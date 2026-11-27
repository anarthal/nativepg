//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/core/lightweight_test.hpp>

#include <system_error>

#include "nativepg/client_errc.hpp"
#include "nativepg/protocol/bind.hpp"
#include "nativepg/request.hpp"
#include "nativepg_internal/check_request.hpp"

using namespace nativepg;
using protocol::detail::check_request;
using std::error_code;

namespace {

request make_request(bool autosync = true)
{
   return request(context{}, autosync);
}

void test_success()
{
    {
        // Extended protocol: parse, bind, describe, execute, sync
        request req = make_request();
        req.add_query("SELECT $1", 42);

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Extended protocol: (parse, bind, describe, execute)x2, sync
        request req = make_request(false);
        req.add_query("SELECT $1", 42);
        req.add_query("SELECT $2", 50);
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Extended protocol: sync
        request req = make_request(false);
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Simple protocol: query
        request req = make_request();
        req.add_simple_query("SELECT 1");

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Extended protocol: (parse, bind, describe, execute, sync)x2
        request req = make_request();
        req.add_query("SELECT $1", 42);
        req.add_query("SELECT $1", 42);

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Simple protocol: query x2
        request req = make_request();
        req.add_simple_query("SELECT 1");
        req.add_simple_query("SELECT 2");

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Mixing: (parse, bind, describe, execute, sync), query, (parse, bind, describe, execute, sync)
        request req = make_request();
        req.add_query("SELECT $1", 42);
        req.add_simple_query("SELECT 1");
        req.add_query("SELECT $1", 42);

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Mixing: query, (parse, bind, describe, execute, sync)
        request req = make_request();
        req.add_simple_query("SELECT 1");
        req.add_query("SELECT $1", 42);

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Mixing: query, (parse, bind, describe, execute, sync), query
        request req = make_request();
        req.add_simple_query("SELECT 1");
        req.add_query("SELECT $1", 42);
        req.add_simple_query("SELECT 2");

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Extended protocol: bind, sync
        request req = make_request(false);
        req.add(protocol::bind{});
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Extended protocol: close, sync
        request req = make_request(false);
        req.add(protocol::close{protocol::portal_or_statement::statement, "stmt"});
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Extended protocol: describe, sync
        request req = make_request(false);
        req.add(protocol::describe{protocol::portal_or_statement::statement, "stmt"});
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Extended protocol: execute, sync
        request req = make_request(false);
        req.add(protocol::execute{.portal_name = {}, .max_num_rows = 0});
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code());
    }
    {
        // Extended protocol: parse, sync
        request req = make_request(false);
        req.add(protocol::parse_t{.statement_name = "stmt", .query = "SELECT 1", .parameter_type_oids = {}});
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code());
    }
}

void test_error()
{
    {
        // Empty request
        request req = make_request();

        BOOST_TEST_EQ(check_request(req), error_code(client_errc::empty_request));
    }

    {
        // parse, bind, describe, execute, query sync
        // A simple query in the middle of an extended batch
        request req = make_request(false);
        req.add_query("SELECT $1", 42);
        req.add_simple_query("SELECT 42");
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code(client_errc::request_mixes_simple_advanced_protocols));
    }
    {
        // bind, query, sync
        // A simple query in the middle of an extended batch
        request req = make_request(false);
        req.add(protocol::bind{});
        req.add_simple_query("SELECT 1");
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code(client_errc::request_mixes_simple_advanced_protocols));
    }
    {
        // query, close, query, sync
        // A simple query in the middle of an extended batch
        request req = make_request(false);
        req.add_simple_query("SELECT 1");
        req.add_close_statement("stmt");
        req.add_simple_query("SELECT 1");
        req.add(protocol::sync{});

        BOOST_TEST_EQ(check_request(req), error_code(client_errc::request_mixes_simple_advanced_protocols));
    }
    {
        // parse, bind, describe, execute
        // Extended batch not terminated by a sync
        request req = make_request(false);
        req.add_query("SELECT $1", 42);

        BOOST_TEST_EQ(check_request(req), error_code(client_errc::request_ends_without_sync));
    }
    {
        // query, parse, bind, describe, execute
        // Extended batch not terminated by a sync
        request req = make_request(false);
        req.add_simple_query("SELECT 50");
        req.add_query("SELECT $1", 42);

        BOOST_TEST_EQ(check_request(req), error_code(client_errc::request_ends_without_sync));
    }
    {
        // parse, sync, parse, bind, describe, execute
        // The first batch is well-formed, but the trailing one lacks a sync
        request req = make_request(false);
        req.add_prepare("SELECT $1", "mystmt");
        req.add(protocol::sync{});
        req.add_query("SELECT $1", 42);

        BOOST_TEST_EQ(check_request(req), error_code(client_errc::request_ends_without_sync));
    }
}

}  // namespace

int main()
{
    test_success();
    test_error();

    return boost::report_errors();
}
