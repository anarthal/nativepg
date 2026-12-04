//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/assert/source_location.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/describe/class.hpp>
#include <boost/describe/operators.hpp>

#include <array>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <vector>

#include "nativepg/client_errc.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/protocol/bind.hpp"
#include "nativepg/protocol/command_complete.hpp"
#include "nativepg/protocol/common.hpp"
#include "nativepg/protocol/data_row.hpp"
#include "nativepg/protocol/describe.hpp"
#include "nativepg/protocol/detail/serialization_context.hpp"
#include "nativepg/protocol/execute.hpp"
#include "nativepg/protocol/parse.hpp"
#include "nativepg/request.hpp"
#include "nativepg/responses/any_request_message.hpp"
#include "nativepg/responses/into.hpp"
#include "nativepg/responses/response_handler.hpp"
#include "nativepg/responses/resultset_callback.hpp"
#include "test_utils/as_printable_tuples.hpp"
#include "test_utils/printing.hpp"
#include "test_utils/response_handler_utils.hpp"
#include "test_utils/test_range_eq.hpp"

using namespace nativepg;
using namespace nativepg::test;
using protocol::format_code;
using std::error_code;
using namespace std::string_view_literals;

namespace {

struct owning_row_description
{
    std::vector<unsigned char> data;
    protocol::row_description msg;

    owning_row_description(
        std::initializer_list<protocol::field_description> descrs,
        boost::source_location loc = BOOST_CURRENT_LOCATION
    )
    {
        // Create the serialized message
        protocol::detail::serialization_context ctx(data);
        ctx.add_integral(static_cast<std::int16_t>(descrs.size()));
        for (const auto& desc : descrs)
        {
            ctx.add_string(desc.name);
            ctx.add_integral(desc.table_oid);
            ctx.add_integral(desc.column_attribute);
            ctx.add_integral(desc.type_oid);
            ctx.add_integral(desc.type_length);
            ctx.add_integral(desc.type_modifier);
            ctx.add_integral(static_cast<std::int16_t>(desc.fmt_code));
        }
        if (!BOOST_TEST_EQ(ctx.error(), error_code()))
        {
            std::cerr << "Called from " << loc << std::endl;
            exit(1);
        }

        // Now create the view to parse it
        auto ec = protocol::parse(data, msg);
        if (!BOOST_TEST_EQ(ec, error_code()))
        {
            std::cerr << "Called from " << loc << std::endl;
            exit(1);
        }
    }

    operator any_request_message() const { return msg; }
};

struct owning_data_row
{
    std::vector<unsigned char> data;
    protocol::data_row msg;

    owning_data_row(
        std::initializer_list<std::string_view> values,
        boost::source_location loc = BOOST_CURRENT_LOCATION
    )
    {
        // Create the serialized message
        protocol::detail::serialization_context ctx(data);
        ctx.add_integral(static_cast<std::int16_t>(values.size()));
        for (const auto value : values)
        {
            ctx.add_integral(static_cast<std::int32_t>(value.size()));
            ctx.add_bytes(value);
        }
        if (!BOOST_TEST_EQ(ctx.error(), error_code()))
        {
            std::cerr << "Called from " << loc << std::endl;
            exit(1);
        }

        // Now create the view to parse it
        auto ec = protocol::parse(data, msg);
        if (!BOOST_TEST_EQ(ec, error_code()))
        {
            std::cerr << "Called from " << loc << std::endl;
            exit(1);
        }
    }

    operator any_request_message() const { return msg; }
};

protocol::field_description make_field_descr(
    std::string_view name,
    std::int32_t type_oid,
    protocol::format_code code
)
{
    return {
        .name = name,
        .table_oid = 0,
        .column_attribute = -1,
        .type_oid = type_oid,
        .type_length = -1,
        .type_modifier = -1,
        .fmt_code = code
    };
}

// Verify that we clear the value
const command_info initial_info{
    .command_complete_tag = "didn't clear",
    .affected_rows = 42,
    .portal_suspended = true,
};

struct user
{
    std::int32_t id;
    std::string name;
};
BOOST_DESCRIBE_STRUCT(user, (), (id, name))
using boost::describe::operators::operator==;
using boost::describe::operators::operator<<;

// Simple queries work (vs. extended protocol queries)
void test_simple_query()
{
    // Test setup
    std::vector<user> users;
    auto cb = into(users);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");

    // Handler setup
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // Rows
    std::vector<user> expected_rows{
        {42, "perico"}
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());
}

// The usual extended query flow works
void test_query()
{
    // Test setup
    std::vector<user> users;
    auto cb = into(users);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_query("SELECT $1", 42);

    // Handler setup
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(5u));

    // Messages
    BOOST_TEST_EQ(feed(cb, protocol::parse_complete{}, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::bind_complete{}, 1u), extended_error{});
    BOOST_TEST_EQ(feed(cb, descrs, 2u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 3u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"50", "pepe"}), 3u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 3u), extended_error{});

    // Rows
    std::vector<user> expected_rows{
        {42, "perico"},
        {50, "pepe"  },
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());
}

// Having excess fields or out of order fields work
void test_field_match_by_name()
{
    // Test setup
    std::vector<user> users;
    auto cb = into(users);
    owning_row_description descrs({
        make_field_descr("name", 25, format_code::text),
        make_field_descr("other", 40, format_code::text),
        make_field_descr("id", 23, format_code::text),
        make_field_descr("yet_another", 50, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"juan", "abc", "10", "value"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"antonio", "def", "21", ""}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // Rows
    std::vector<user> expected_rows{
        {10, "juan"   },
        {21, "antonio"},
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());
};

// Binary fields are supported
void test_binary()
{
    // Setup
    std::vector<user> users;
    auto cb = into(users);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::binary),
        make_field_descr("name", 25, format_code::binary),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"\0\0\0\x2a"sv, "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // Rows
    std::vector<user> expected_rows{
        {42, "perico"},
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());
}

// A certain level of type coercing is supported
void test_type_conversions()
{
    // Setup
    std::vector<user> users;
    auto cb = into(users);
    owning_row_description descrs({
        make_field_descr("id", 21, format_code::binary),  // int2
        make_field_descr("name", 25, format_code::binary),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"\0\x2a"sv, "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // Rows
    std::vector<user> expected_rows{
        {42, "perico"},
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());
}

// If a command_info is supplied, it's populated from the CommandComplete tag,
// including the affected row count when the tag conveys it
void test_command_info_affected_rows()
{
    // Test setup
    std::vector<user> users;
    command_info info{initial_info};
    auto cb = into(users, &info);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"50", "pepe"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{.tag = "SELECT 2"}, 0u), extended_error{});

    // command_info was populated
    const command_info expected_info{
        .command_complete_tag = "SELECT 2",
        .affected_rows = 2u,
        .portal_suspended = false,
    };
    BOOST_TEST_EQ(info, expected_info);
}

// A command_info is still populated when the tag has no affected row count.
// The tag is recorded but affected_rows stays empty.
void test_command_info_no_affected_rows()
{
    // Test setup
    std::vector<user> users;
    command_info info{initial_info};
    auto cb = into(users, &info);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{.tag = "CREATE TABLE"}, 0u), extended_error{});

    // command_info records the tag, but there's no affected row count
    const command_info expected_info{
        .command_complete_tag = "CREATE TABLE",
        .affected_rows = {},
        .portal_suspended = false,
    };
    BOOST_TEST_EQ(info, expected_info);
}

// Parsing the tag is best-effort: a malformed tag is recorded verbatim and does
// not produce an error, it just leaves affected_rows empty
void test_command_info_invalid_tag()
{
    // Test setup
    std::vector<user> users;
    command_info info{initial_info};
    auto cb = into(users, &info);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{.tag = "INSERT 0 bad"}, 0u), extended_error{});

    // The tag is recorded verbatim, but couldn't be parsed into a row count
    const command_info expected_info{
        .command_complete_tag = "INSERT 0 bad",
        .affected_rows = {},
        .portal_suspended = false,
    };
    BOOST_TEST_EQ(info, expected_info);
}

// A PortalSuspended (rather than CommandComplete) sets the portal_suspended flag
void test_command_info_portal_suspended()
{
    // Test setup
    std::vector<user> users;
    command_info info{initial_info};
    auto cb = into(users, &info);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_query("SELECT $1", 42);
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(5u));

    // Messages: the max row count in the Execute was reached, so we get a PortalSuspended
    BOOST_TEST_EQ(feed(cb, protocol::parse_complete{}, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::bind_complete{}, 1u), extended_error{});
    BOOST_TEST_EQ(feed(cb, descrs, 2u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 3u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::portal_suspended{}, 3u), extended_error{});

    // portal_suspended is set; there was no CommandComplete tag
    const command_info expected_info{
        .command_complete_tag = "",
        .affected_rows = {},
        .portal_suspended = true,
    };
    BOOST_TEST_EQ(info, expected_info);
}

// Not passing a command_info is fine: the CommandComplete is simply not recorded
void test_null_info_command_complete()
{
    // Test setup
    std::vector<user> users;
    auto cb = into(users);  // no command_info
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{.tag = "SELECT 1"}, 0u), extended_error{});

    std::vector<user> expected_rows{
        {42, "perico"}
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());
}

// Not passing a command_info is fine even on a PortalSuspended
void test_null_info_portal_suspended()
{
    // Test setup
    std::vector<user> users;
    auto cb = into(users);  // no command_info
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_query("SELECT $1", 42);
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(5u));

    // Messages
    BOOST_TEST_EQ(feed(cb, protocol::parse_complete{}, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::bind_complete{}, 1u), extended_error{});
    BOOST_TEST_EQ(feed(cb, descrs, 2u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 3u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::portal_suspended{}, 3u), extended_error{});

    std::vector<user> expected_rows{
        {42, "perico"}
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());
}

// Spotcheck the callback version
void test_callback()
{
    // Test setup
    std::vector<user> users;
    auto cb = resultset_callback<user>([&users](user&& u) { users.push_back(std::move(u)); });
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");

    // Handler setup
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"50", "pepe"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // Rows
    std::vector<user> expected_rows{
        {42, "perico"},
        {50, "pepe"  },
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());
}

void test_callback_info()
{
    // Test setup
    std::vector<user> users;
    command_info info{initial_info};
    auto cb = resultset_callback<user>([&users](user&& u) { users.push_back(std::move(u)); }, &info);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");

    // Handler setup
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"50", "pepe"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{"SELECT 18"}, 0u), extended_error{});

    // Rows
    std::vector<user> expected_rows{
        {42, "perico"},
        {50, "pepe"  },
    };
    BOOST_TEST_ALL_EQ(users.begin(), users.end(), expected_rows.begin(), expected_rows.end());

    // Command info
    const command_info expected_info{
        .command_complete_tag = "SELECT 18",
        .affected_rows = 18,
        .portal_suspended = false,
    };
    BOOST_TEST_EQ(info, expected_info);
}

// If a field is not present, that's an error.
// Since it's a user error, other messages for this resultset are accepted.
void test_error_field_not_present()
{
    // Setup
    std::vector<user> users;
    auto cb = into(users);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),  // name is missing
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{client_errc::field_not_found});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"50", "pepe"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});
}

// If a field has an incompatible type, that's an error
void test_error_incompatible_field_type()
{
    // Setup
    std::vector<user> users;
    auto cb = into(users);
    owning_row_description descrs({
        make_field_descr("id", 25, format_code::text),  // should be a number rather than text
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{client_errc::incompatible_field_type});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});
}

//
// Matching by position (e.g. std::tuple row types)
//

using tuple_row = std::tuple<std::int32_t, std::string>;

// Fields are matched by position, so the names the query uses are irrelevant
void test_positional_success()
{
    // Setup
    std::vector<tuple_row> rows;
    auto cb = into(rows);
    owning_row_description descrs({
        // The names don't match the tuple elements in any way
        make_field_descr("zzz", 23, format_code::text),
        make_field_descr("yyy", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"50", "pepe"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // Rows
    const std::array<tuple_row, 2u> expected{
        tuple_row{42, "perico"},
        tuple_row{50, "pepe"  },
    };
    test_range_eq(rows | as_printable_tuples, expected | as_printable_tuples);
}

// If the resultset has more fields than the row type, the extra trailing ones are discarded
void test_positional_excess_fields_discarded()
{
    // Setup
    std::vector<tuple_row> rows;
    auto cb = into(rows);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
        make_field_descr("other", 23, format_code::text),
        make_field_descr("yet_another", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico", "90", "unused"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // Rows: only the first two fields were used
    const std::array<tuple_row, 1u> expected{
        tuple_row{42, "perico"},
    };
    test_range_eq(rows | as_printable_tuples, expected | as_printable_tuples);
}

// A resultset with no rows is fine
void test_positional_no_rows()
{
    // Setup
    std::vector<tuple_row> rows;
    auto cb = into(rows);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages: no DataRow at all
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // Rows
    BOOST_TEST_EQ(rows.size(), 0u);
}

// If the resultset has less fields than the row type, that's an error.
// Since it's a user error, other messages for this resultset are accepted.
void test_positional_error_not_enough_fields()
{
    // Setup
    std::vector<tuple_row> rows;
    auto cb = into(rows);
    owning_row_description descrs({
        make_field_descr("id", 23, format_code::text),  // the tuple has two elements
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{client_errc::field_not_found});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // No rows were parsed
    BOOST_TEST_EQ(rows.size(), 0u);
}

// If a field has a type that is incompatible with the element in that position,
// we get an error while checking metadata
void test_positional_error_incompatible_field_type()
{
    // Setup
    std::vector<tuple_row> rows;
    auto cb = into(rows);
    owning_row_description descrs({
        make_field_descr("id", 25, format_code::text),  // should be a number rather than text
        make_field_descr("name", 25, format_code::text),
    });
    request req;
    req.add_simple_query("SELECT 1");
    BOOST_TEST_EQ(cb.setup(req, 0u), handler_setup_result(1u));

    // Messages
    BOOST_TEST_EQ(feed(cb, descrs, 0u), extended_error{client_errc::incompatible_field_type});
    BOOST_TEST_EQ(feed(cb, owning_data_row({"42", "perico"}), 0u), extended_error{});
    BOOST_TEST_EQ(feed(cb, protocol::command_complete{}, 0u), extended_error{});

    // No rows were parsed
    BOOST_TEST_EQ(rows.size(), 0u);
}

// TODO: parsing errors
// TODO: queries with no data
// TODO: properly test all types and what they support
// TODO: all error conditions when parsing
// TODO: test the setup() function

}  // namespace

int main()
{
    test_simple_query();
    test_query();
    test_field_match_by_name();
    test_binary();
    test_type_conversions();
    test_callback();
    test_callback_info();

    test_error_field_not_present();
    test_error_incompatible_field_type();

    test_command_info_affected_rows();
    test_command_info_no_affected_rows();
    test_command_info_invalid_tag();
    test_command_info_portal_suspended();
    test_null_info_command_complete();
    test_null_info_portal_suspended();

    test_positional_success();
    test_positional_excess_fields_discarded();
    test_positional_no_rows();
    test_positional_error_not_enough_fields();
    test_positional_error_incompatible_field_type();

    return boost::report_errors();
}
