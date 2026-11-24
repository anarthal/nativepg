//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/assert/source_location.hpp>
#include <boost/core/lightweight_test.hpp>

#include <cstdint>
#include <initializer_list>
#include <optional>
#include <ostream>
#include <source_location>
#include <span>
#include <string_view>

#include "nativepg/protocol/bind.hpp"
#include "nativepg/protocol/common.hpp"
#include "nativepg/protocol/sync.hpp"
#include "nativepg/request.hpp"
#include "test_utils/test_range_eq.hpp"

using namespace nativepg;
using namespace nativepg::test;

namespace nativepg {
const context& test_context()
{
    static const context ctx;
    return ctx;
}

request make_request(bool autosync = true) { return request(test_context(), autosync); }

struct context_parameter
{
};

template <>
struct serialize_field_traits<context_parameter>
{
    static constexpr std::int32_t oid = 0;

    static std::error_code serialize(
        const context_parameter&,
        protocol::format_code,
        std::vector<unsigned char>& to,
        const context& ctx
    )
    {
        to.push_back(static_cast<unsigned char>(&ctx == &test_context() ? 0x2a : 0u));
        return {};
    }
};

std::ostream& operator<<(std::ostream& os, request_message_type type)
{
    switch (type)
    {
        case request_message_type::bind: return os << "bind";
        case request_message_type::close: return os << "close";
        case request_message_type::describe: return os << "describe";
        case request_message_type::execute: return os << "execute";
        case request_message_type::flush: return os << "flush";
        case request_message_type::parse: return os << "parse";
        case request_message_type::query: return os << "query";
        case request_message_type::sync: return os << "sync";
        default: return os << "<unknown request_message_type>";
    }
}

}  // namespace nativepg

namespace {

void check_payload(
    const request& req,
    std::initializer_list<unsigned char> expected,
    std::source_location loc = std::source_location::current()
)
{
    test_range_eq(req.payload(), expected, loc);
}

void check_messages(
    const request& req,
    std::initializer_list<request_message_type> expected,
    std::source_location loc = std::source_location::current()
)
{
    test_range_eq(req.messages(), expected, loc);
}

// Simple query
void test_simple_query()
{
    request req = make_request();
    req.add_simple_query("select 1;");

    check_payload(
        req,
        {0x51, 0x00, 0x00, 0x00, 0x0e, 0x73, 0x65, 0x6c, 0x65, 0x63, 0x74, 0x20, 0x31, 0x3b, 0x00}
    );
    check_messages(req, {request_message_type::query});
}

// Query with parameters, static interface
void test_query()
{
    request req = make_request();
    req.add_query("SELECT $1, $2", std::int32_t(42), "value");

    // clang-format off
    check_payload(req, {
        // Parse
        0x50, 0x00, 0x00, 0x00, 0x1d, 0x00, 0x53, 0x45, 0x4c, 0x45,
        0x43, 0x54, 0x20, 0x24, 0x31, 0x2c, 0x20, 0x24, 0x32, 0x00,
        0x00, 0x02, 0x00, 0x00, 0x00, 0x17, 0x00, 0x00, 0x00, 0x19,

        // Bind
        0x42, 0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00, 0x01, 0x00,
        0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
        0x2a, 0x00, 0x00, 0x00, 0x05, 0x76, 0x61, 0x6c, 0x75, 0x65,
        0x00, 0x00,

        // Describe
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(
        req,
        {
            request_message_type::parse,
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::sync,
        }
    );
}

void test_query_text()
{
    request req = make_request();
    req.add_query("SELECT $1, $2", {.param_format = protocol::format_code::text}, std::int32_t(42), "value");

    // clang-format off
    check_payload(req, {
        // Parse
        0x50, 0x00, 0x00, 0x00, 0x1d, 0x00, 0x53, 0x45, 0x4c, 0x45,
        0x43, 0x54, 0x20, 0x24, 0x31, 0x2c, 0x20, 0x24, 0x32, 0x00,
        0x00, 0x02, 0x00, 0x00, 0x00, 0x17, 0x00, 0x00, 0x00, 0x19,

        // Bind
        0x42, 0x00, 0x00, 0x00, 0x1b, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x02, 0x00, 0x00, 0x00, 0x02, 0x34, 0x32, 0x00, 0x00, 0x00,
        0x05, 0x76, 0x61, 0x6c, 0x75, 0x65, 0x00, 0x00,

        // Describe
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(
        req,
        {
            request_message_type::parse,
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::sync,
        }
    );
}

// TODO: max num rows, result format codes

// Prepare
void test_prepare_untyped()
{
    request req = make_request();
    req.add_prepare("SELECT $1, $2", "myname");

    // clang-format off
    check_payload(req, {
        // Parse
        0x50, 0x00, 0x00, 0x00, 0x1b, 0x6d, 0x79, 0x6e,
        0x61, 0x6d, 0x65, 0x00, 0x53, 0x45, 0x4c, 0x45,
        0x43, 0x54, 0x20, 0x24, 0x31, 0x2c, 0x20, 0x24,
        0x32, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04,
    });
    // clang-format on

    check_messages(req, {request_message_type::parse, request_message_type::sync});
}

void test_prepare_typed()
{
    statement<std::int32_t, std::string_view> stmt{"myname"};
    request req = make_request();
    req.add_prepare("SELECT $1, $2", stmt);

    // clang-format off
    check_payload(req, {
        // Parse
        0x50, 0x00, 0x00, 0x00, 0x23, 0x6d, 0x79, 0x6e, 0x61, 0x6d,
        0x65, 0x00, 0x53, 0x45, 0x4c, 0x45, 0x43, 0x54, 0x20, 0x24,
        0x31, 0x2c, 0x20, 0x24, 0x32, 0x00, 0x00, 0x02, 0x00, 0x00,
        0x00, 0x17, 0x00, 0x00, 0x00, 0x19,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04,
    });
    // clang-format on

    check_messages(req, {request_message_type::parse, request_message_type::sync});
}

// Execute
void test_execute_untyped()
{
    request req = make_request();
    req.add_execute(
        "myname",
        make_serializable_refs(test_context(), 42, "value"),
        {.param_format = protocol::format_code::text}
    );

    // clang-format off
    check_payload(req, {
        // Bind
        0x42, 0x00, 0x00, 0x00, 0x21, 0x00, 0x6d, 0x79, 0x6e, 0x61,
        0x6d, 0x65, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
        0x02, 0x34, 0x32, 0x00, 0x00, 0x00, 0x05, 0x76, 0x61, 0x6c,
        0x75, 0x65, 0x00, 0x00,

        // Describe
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(
        req,
        {
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::sync,
        }
    );
}

void test_bind_context_capture()
{
    const context_parameter param;
    auto params = make_serializable_refs(test_context(), param);
    protocol::bind msg{
        .portal_name = "",
        .statement_name = "",
        .parameter_fmt_codes = protocol::format_code::binary,
        .parameters = params,
        .result_fmt_codes = protocol::format_code::text,
    };
    std::vector<unsigned char> payload;
    BOOST_TEST(!protocol::serialize(msg, payload));

    std::initializer_list<unsigned char> expected{
        0x42, 0x00, 0x00, 0x00, 0x13, 0x00, 0x00, 0x00, 0x01, 0x00,
        0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x2a, 0x00, 0x00,
    };
    test_range_eq(payload, expected);

    request req = make_request(false);
    req.add_execute(statement<context_parameter>{"s"}, context_parameter{});
    BOOST_TEST_EQ(req.payload()[18], 0x2a);
}

// NULL parameters. An empty optional is encoded as a -1 length, followed by no value bytes
void test_execute_null_text()
{
    request req = make_request();
    req.add_execute(
        "myname",
        make_serializable_refs(test_context(), std::optional<std::int32_t>(), "value"),
        {.param_format = protocol::format_code::text}
    );

    // clang-format off
    check_payload(req, {
        // Bind. Note the 0xffffffff length for the 1st parameter, with no value bytes
        0x42, 0x00, 0x00, 0x00, 0x1f, 0x00, 0x6d, 0x79, 0x6e, 0x61,
        0x6d, 0x65, 0x00, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0xff,
        0xff, 0x00, 0x00, 0x00, 0x05, 0x76, 0x61, 0x6c, 0x75, 0x65,
        0x00, 0x00,

        // Describe
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(
        req,
        {
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::sync,
        }
    );
}

// A NULL is encoded the same way regardless of the format code. This also checks
// that the lengths of the surrounding parameters are unaffected
void test_execute_null_binary_mixed()
{
    request req = make_request();
    req.add_execute(
        "s",
        make_serializable_refs(
            test_context(),
            std::int32_t(1),
            std::optional<std::int32_t>(),
            std::optional<std::int32_t>(7)
        ),
        {.param_format = protocol::format_code::binary}
    );

    // clang-format off
    check_payload(req, {
        // Bind
        0x42, 0x00, 0x00, 0x00, 0x23, 0x00, 0x73, 0x00, 0x00, 0x01,
        0x00, 0x01, 0x00, 0x03,
        0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x01,  // 1
        0xff, 0xff, 0xff, 0xff,                          // NULL
        0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x07,  // 7
        0x00, 0x00,

        // Describe
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(
        req,
        {
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::sync,
        }
    );
}

// A per-parameter list of format codes applies each code to its own parameter
void test_execute_format_code_list()
{
    constexpr protocol::format_code codes[]{protocol::format_code::text, protocol::format_code::binary};

    request req = make_request();
    req.add_execute(
        "myname",
        make_serializable_refs(test_context(), std::int32_t(42), std::int32_t(42)),
        {.param_format = std::span<const protocol::format_code>(codes)}
    );

    // clang-format off
    check_payload(req, {
        // Bind. The same value is serialized as text and as binary
        0x42, 0x00, 0x00, 0x00, 0x24, 0x00, 0x6d, 0x79, 0x6e, 0x61,
        0x6d, 0x65, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00,
        0x02,
        0x00, 0x00, 0x00, 0x02, 0x34, 0x32,              // "42"
        0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x2a,  // 42
        0x00, 0x00,

        // Describe
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on
}

void test_execute_typed()
{
    statement<std::int32_t, std::string_view> stmt{"myname"};
    request req = make_request();
    req.add_execute(stmt, 42, "value");

    // clang-format off
    check_payload(req, {
        // Bind
        0x42, 0x00, 0x00, 0x00, 0x25, 0x00, 0x6d, 0x79, 0x6e, 0x61,
        0x6d, 0x65, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x02, 0x00,
        0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x2a, 0x00, 0x00, 0x00,
        0x05, 0x76, 0x61, 0x6c, 0x75, 0x65, 0x00, 0x00,

        // Describe
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(
        req,
        {
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::sync,
        }
    );
}

void test_execute_typed_optional_args()
{
    statement<std::int32_t, std::string_view> stmt{"myname"};
    request req = make_request();
    req.add_execute(
        stmt,
        {
            .param_format = protocol::format_code::binary,
            .result_format = protocol::format_code::binary,
            .max_num_rows = 2,
        },
        42,
        "value"
    );

    // clang-format off
    check_payload(req, {
        // Bind
        0x42, 0x00, 0x00, 0x00, 0x27, 0x00, 0x6d, 0x79, 0x6e, 0x61,
        0x6d, 0x65, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x02, 0x00,
        0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x2a, 0x00, 0x00, 0x00,
        0x05, 0x76, 0x61, 0x6c, 0x75, 0x65, 0x00, 0x01, 0x00, 0x01,

        // Describe
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x02,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(
        req,
        {
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::sync,
        }
    );
}

// Describe
void test_describe_statement()
{
    request req = make_request();
    req.add_describe_statement("myname");

    // clang-format off
    check_payload(req, {
        // Describe
        0x44, 0x00, 0x00, 0x00, 0x0c, 0x53, 0x6d, 0x79, 0x6e, 0x61, 0x6d, 0x65, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(req, {request_message_type::describe, request_message_type::sync});
}

void test_describe_portal()
{
    request req = make_request();
    req.add_describe_portal("myname");

    // clang-format off
    check_payload(req, {
        // Describe
        0x44, 0x00, 0x00, 0x00, 0x0c, 0x50, 0x6d, 0x79, 0x6e, 0x61, 0x6d, 0x65, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(req, {request_message_type::describe, request_message_type::sync});
}

// Close
void test_close_statement()
{
    request req = make_request();
    req.add_close_statement("myname");

    // clang-format off
    check_payload(req, {
        // Describe
        0x43, 0x00, 0x00, 0x00, 0x0c, 0x53, 0x6d, 0x79, 0x6e, 0x61, 0x6d, 0x65, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(req, {request_message_type::close, request_message_type::sync});
}

void test_close_portal()
{
    request req = make_request();
    req.add_close_portal("myname");

    // clang-format off
    check_payload(req, {
        // Describe
        0x43, 0x00, 0x00, 0x00, 0x0c, 0x50, 0x6d, 0x79, 0x6e, 0x61, 0x6d, 0x65, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04
    });
    // clang-format on

    check_messages(req, {request_message_type::close, request_message_type::sync});
}

// TODO: add with individual protocol messages

// Advanced patterns involving turning off autosync
void test_prepare_batch()
{
    request req = make_request(false);
    req.add_prepare("SELECT $1, $2", "myname")
        .add_prepare("SELECT 'hello'", "othername")
        .add(protocol::sync{});

    // clang-format off
    check_payload(req, {
        // Parse 1
        0x50, 0x00, 0x00, 0x00, 0x1b, 0x6d, 0x79, 0x6e,
        0x61, 0x6d, 0x65, 0x00, 0x53, 0x45, 0x4c, 0x45,
        0x43, 0x54, 0x20, 0x24, 0x31, 0x2c, 0x20, 0x24,
        0x32, 0x00, 0x00, 0x00,

        // Parse 2
        0x50, 0x00, 0x00, 0x00, 0x1f, 0x6f, 0x74, 0x68,
        0x65, 0x72, 0x6e, 0x61, 0x6d, 0x65, 0x00, 0x53,
        0x45, 0x4c, 0x45, 0x43, 0x54, 0x20, 0x27, 0x68,
        0x65, 0x6c, 0x6c, 0x6f, 0x27, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04,
    });
    // clang-format on

    check_messages(
        req,
        {request_message_type::parse, request_message_type::parse, request_message_type::sync}
    );
}

void test_execute_batch()
{
    request req = make_request(false);
    statement<int, std::string_view> stmt{"myname"};
    req.add_execute(stmt, {.param_format = protocol::format_code::text}, 42, "value")
        .add_execute("othername", {}, {.param_format = protocol::format_code::text})
        .add(protocol::sync{});

    // clang-format off
    check_payload(req, {
        // Bind 1
        0x42, 0x00, 0x00, 0x00, 0x21, 0x00, 0x6d, 0x79, 0x6e, 0x61,
        0x6d, 0x65, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
        0x02, 0x34, 0x32, 0x00, 0x00, 0x00, 0x05, 0x76, 0x61, 0x6c,
        0x75, 0x65, 0x00, 0x00,

        // Describe 1
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute 1
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Bind 2
        0x42, 0x00, 0x00, 0x00, 0x15, 0x00, 0x6f, 0x74, 0x68, 0x65,
        0x72, 0x6e, 0x61, 0x6d, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00,

        // Describe 2
        0x44, 0x00, 0x00, 0x00, 0x06, 0x50, 0x00,

        // Execute 2
        0x45, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00,

        // Sync
        0x53, 0x00, 0x00, 0x00, 0x04,
    });
    // clang-format on

    check_messages(
        req,
        {
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::bind,
            request_message_type::describe,
            request_message_type::execute,
            request_message_type::sync,
        }
    );
}

}  // namespace

int main()
{
    test_simple_query();

    test_query();
    test_query_text();

    test_prepare_untyped();
    test_prepare_typed();

    test_execute_untyped();
    test_bind_context_capture();
    test_execute_null_text();
    test_execute_null_binary_mixed();
    test_execute_format_code_list();
    test_execute_typed();
    test_execute_typed_optional_args();

    test_describe_statement();
    test_describe_portal();

    test_close_statement();
    test_close_portal();

    test_prepare_batch();
    test_execute_batch();

    return boost::report_errors();
}