//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/core/lightweight_test.hpp>

#include <cstddef>
#include <vector>

#include "nativepg/client_errc.hpp"
#include "nativepg/context.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/protocol/bind.hpp"
#include "nativepg/protocol/command_complete.hpp"
#include "nativepg/protocol/data_row.hpp"
#include "nativepg/protocol/describe.hpp"
#include "nativepg/protocol/parse.hpp"
#include "nativepg/request.hpp"
#include "nativepg/responses/any_request_message.hpp"
#include "nativepg/responses/error_into.hpp"
#include "nativepg/responses/response.hpp"
#include "nativepg/responses/response_handler.hpp"
#include "nativepg_internal/check_request.hpp"
#include "test_utils/printing.hpp"
#include "test_utils/response_handler_utils.hpp"
#include "test_utils/test_range_eq.hpp"

using namespace nativepg;

namespace {
const context test_ctx;
}
using namespace nativepg::test;
using kind = any_request_message::kind;

namespace {

request make_request(bool autosync = true)
{
    return request(context{}, autosync);
}


// Templating on num_msgs tests that we support heterogeneous types
template <std::size_t num_msgs>
struct mock_handler
{
    std::vector<on_msg_args> msgs;
    extended_error err_to_return;  // will be reported by on_message

    handler_setup_result setup(const request&, std::size_t offset, const context& ) { return {offset + num_msgs}; }
    void on_message(const any_request_message& msg, std::size_t offset, extended_error& err)
    {
        msgs.push_back({msg.type(), offset});
        err = err_to_return;
    }
};

void test_two_handlers()
{
    // Test setup
    request req = make_request();
    req.add_query("SELECT 1", {});
    response res{mock_handler<2>{}, mock_handler<3>{}};
    extended_error err;

    // Handler setup
    BOOST_TEST_EQ(res.setup(req, 0u, test_ctx), handler_setup_result(5u));

    // The 1st handler manages the first 2 request messages, the 2nd the other ones
    BOOST_TEST_EQ(feed(res, protocol::parse_complete{}, 0u), extended_error{});
    BOOST_TEST_EQ(feed(res, protocol::bind_complete{}, 1u), extended_error{});
    BOOST_TEST_EQ(feed(res, protocol::row_description{}, 2u), extended_error{});
    BOOST_TEST_EQ(feed(res, protocol::data_row{}, 3u), extended_error{});
    BOOST_TEST_EQ(feed(res, protocol::command_complete{}, 3u), extended_error{});

    // Result
    BOOST_TEST_EQ(err, extended_error{});

    // Check messages
    const on_msg_args expected1[] = {
        {kind::parse_complete, 0u},
        {kind::bind_complete,  1u},
    };
    const on_msg_args expected2[] = {
        {kind::row_description,  2u},
        {kind::data_row,         3u},
        {kind::command_complete, 3u},
    };
    test_range_eq(std::get<0>(res.handlers()).msgs, expected1);
    test_range_eq(std::get<1>(res.handlers()).msgs, expected2);
}

struct context_handler
{
    const context* ctx_seen{};

    handler_setup_result setup(const request&, std::size_t offset, const context& ctx)
    {
        ctx_seen = &ctx;
        return {offset + 1u};
    }
    void on_message(const any_request_message&, std::size_t, extended_error&) {}
};

void test_context_setup()
{
    request req = make_request();
    req.add_simple_query("SELECT 1");
    context ctx;
    extended_error err;
    response res{
        error_into{context_handler{}, err}
    };
    response_handler_ref handler{&res};

    BOOST_TEST_EQ(protocol::detail::setup_request(req, handler, ctx), std::error_code());
    BOOST_TEST(std::get<0>(res.handlers()).handler().ctx_seen == &ctx);
}

// Errors are forwarded to the inner handler
void test_errors()
{
    // Setup
    const extended_error first_error{client_errc::field_not_found, std::string("error")};
    const extended_error second_error{client_errc::incompatible_field_type, std::string("other")};
    request req = make_request();
    response res{mock_handler<1>{}, mock_handler<1>{}, mock_handler<1>{}, mock_handler<1>{}};
    std::get<1>(res.handlers()).err_to_return = first_error;
    std::get<2>(res.handlers()).err_to_return = second_error;
    BOOST_TEST_EQ(res.setup(req, 0u, test_ctx), 4u);

    // Call the handler
    BOOST_TEST_EQ(feed(res, protocol::parse_complete{}, 0u), extended_error{});
    BOOST_TEST_EQ(feed(res, protocol::parse_complete{}, 1u), first_error);
    BOOST_TEST_EQ(feed(res, protocol::parse_complete{}, 2u), second_error);
    BOOST_TEST_EQ(feed(res, protocol::parse_complete{}, 3u), extended_error{});
}

// Response can be copied
void test_copy()
{
    response res{mock_handler<1>{}, mock_handler<2>{}};
    auto res2 = res;
    res2 = res;
}

// Response can be moved
void test_move()
{
    response res{mock_handler<1>{}, mock_handler<2>{}};
    response res2{mock_handler<1>{}, mock_handler<2>{}};
    response<mock_handler<1>, mock_handler<2>> res3{std::move(res)};
    res3 = std::move(res2);
}

// The deduction guide works correctly
void test_deduction_guide()
{
    using h1 = mock_handler<1>;
    using h2 = mock_handler<2>;

    h1 h1_lvalue;
    const h1 h1_const;

    response res{h1_lvalue, h1_const, h1{}, h2{}};

    static_assert(std::is_same_v<decltype(res), response<h1, h1, h1, h2>>);
}

}  // namespace

int main()
{
    test_two_handlers();
    test_errors();
    test_context_setup();
    test_deduction_guide();
    test_copy();
    test_move();

    return boost::report_errors();
}