//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/assert.hpp>
#include <boost/assert/source_location.hpp>
#include <boost/capy/buffers.hpp>
#include <boost/capy/cond.hpp>
#include <boost/capy/error.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>
#include <boost/capy/test/read_stream.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/corosio/delay.hpp>
#include <boost/describe/class.hpp>
#include <boost/describe/operators.hpp>

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "nativepg/client_errc.hpp"
#include "nativepg/connection.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/request.hpp"
#include "nativepg/responses/into.hpp"
#include "nativepg/sqlstate_cond.hpp"
#include "test_utils/connection_utils.hpp"
#include "test_utils/corosio_utils.hpp"
#include "test_utils/printing.hpp"
#include "test_utils/test_cond_eq.hpp"
#include "test_utils/test_range_eq.hpp"
#include "test_utils/test_string_contains.hpp"

// Covers connection::copy_in

namespace capy = boost::capy;
namespace corosio = boost::corosio;
using namespace nativepg;
using namespace nativepg::test;
using namespace std::string_view_literals;
using namespace std::chrono_literals;

namespace {

struct row_copy
{
    int id;
    std::string name;
};
BOOST_DESCRIBE_STRUCT(row_copy, (), (id, name))

using boost::describe::operators::operator==;
using boost::describe::operators::operator<<;

// The error reported by failing_stream
const std::error_code stream_error = std::make_error_code(std::errc::io_error);

// TODO: duplicated
capy::task<> check_copy_rows(
    connection& conn,
    std::span<const row_copy> expected,
    boost::source_location loc = BOOST_CURRENT_LOCATION
)
{
    std::vector<row_copy> actual;
    request req_check;
    req_check.add_query("SELECT id, name FROM copy_in_test ORDER BY id");
    if (!co_await checked_exec(conn, req_check, into(actual), loc))
        co_return;
    test_range_eq(actual, expected, loc);
}

// The stream is drained in several separate read_some() calls,
// and all the rows reach the server
capy::task<> test_success()
{
    // Setup
    auto conn = co_await establish_connection();

    if (!co_await checked_exec(conn, "CREATE TEMPORARY TABLE copy_in_test (id INT, name TEXT)"))
        co_return;

    // Run the copy
    request req;
    req.add_query("COPY copy_in_test FROM STDIN");

    capy::test::read_stream input{{}, 8u};  // max 8 bytes per read
    input.provide("1\tone\n2\ttwo\n3\tthree\n");

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);
    if (!check_success(ec, diag))
        co_return;

    // The server reports how many rows it copied
    BOOST_TEST_EQ(rows, 3u);

    // The rows made it into the table
    const row_copy expected[] = {
        {.id = 1, .name = "one"  },
        {.id = 2, .name = "two"  },
        {.id = 3, .name = "three"},
    };
    co_await check_copy_rows(conn, expected);

    co_await check_connection_usable(conn);
}

// The stream is empty: it reports EOF on the first read
capy::task<> test_success_no_data()
{
    // Setup
    auto conn = co_await establish_connection();

    if (!co_await checked_exec(conn, "CREATE TEMPORARY TABLE copy_in_test (id INT, name TEXT)"))
        co_return;

    // Run the copy
    request req;
    req.add_query("COPY copy_in_test FROM STDIN");

    capy::test::read_stream input;

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);
    if (!check_success(ec, diag))
        co_return;

    // The server reports how many rows it copied
    BOOST_TEST_EQ(rows, 0u);

    // No rows were copied
    co_await check_copy_rows(conn, {});

    co_await check_connection_usable(conn);
}

// The server rejects the request, so it never asks us for data
capy::task<> test_server_rejects_copy()
{
    // Setup
    auto conn = co_await establish_connection();

    // The target table doesn't exist
    request req;
    req.add_query("COPY copy_in_nonexistent FROM STDIN");

    capy::test::read_stream input;
    input.provide("1\tone\n");

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);

    // The server's error is reported
    test_cond_eq(ec, sqlstate_cond::undefined_table);
    test_string_contains(diag.message(), "copy_in_nonexistent");

    // We never got asked for data, so the stream wasn't touched
    BOOST_TEST_EQ(input.available(), 6u);

    // A rejected request is not a protocol error
    co_await check_connection_usable(conn);
}

// Ensure that we do not keep sending data once we receive an error.
// This stream keeps spitting data forever, and never reports EOF.
// If we don't stop reading, the test will fail by timeout.
// Note: can't be local to the test, since it has a member template
class infinite_stream
{
    capy::test::read_stream stream_;

public:
    infinite_stream()
    {
        stream_.provide("1\tone\n2\ttwo\tthree\n");  // Malformed row
    }

    template <capy::MutableBufferSequence Buffers>
    capy::task<capy::results<std::size_t>> read_some(Buffers buffs)
    {
        while (true)
        {
            // If we have something, return it
            auto [ec, n] = co_await stream_.read_some(buffs);
            if (ec != capy::cond::eof)
                co_return {ec, n};

            // Sleep for a brief period of time, to return to the event loop.
            // yield does not seem to work here
            static_cast<void>(co_await corosio::delay(1ms));

            // Replenish the data
            stream_.provide("more_data");
        }
    }
};

// The server rejects our data while we're sending it
capy::task<> test_server_error_mid_copy()
{
    // Setup
    auto conn = co_await establish_connection();

    if (!co_await checked_exec(conn, "CREATE TEMPORARY TABLE copy_in_test (id INT, name TEXT)"))
        co_return;

    request req;
    req.add_query("COPY copy_in_test FROM STDIN");
    infinite_stream input;

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);

    // The server's error is reported
    test_cond_eq(ec, sqlstate_cond::bad_copy_file_format);
    BOOST_TEST_NOT(diag.message().empty());

    // No data was copied
    co_await check_copy_rows(conn, {});

    // A rejected copy is not a protocol error
    co_await check_connection_usable(conn);
}

// The request has no messages that could make the server enter copy-in mode
capy::task<> test_request_cannot_copy()
{
    // Setup
    auto conn = co_await establish_connection();

    // Only Execute and Query messages can trigger a copy
    request req;
    req.add_prepare("SELECT 1", "stmt_copy_in");

    capy::test::read_stream input;
    input.provide("1\tone\n");

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);

    // The request is rejected before anything reaches the server
    BOOST_TEST_EQ(ec, std::error_code(client_errc::incompatible_response_type));
    BOOST_TEST(diag.message().empty());
    BOOST_TEST_EQ(input.available(), 6u);

    co_await check_connection_usable(conn);
}

// The request runs successfully, but never asks us for data
capy::task<> test_request_without_copies()
{
    // Setup
    auto conn = co_await establish_connection();

    request req;
    req.add_query("SELECT 1");

    capy::test::read_stream input;
    input.provide("1\tone\n");

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);

    BOOST_TEST_EQ(ec, std::error_code(client_errc::incompatible_response_type));
    BOOST_TEST(diag.message().empty());

    // We never got asked for data, so the stream wasn't touched
    BOOST_TEST_EQ(input.available(), 6u);

    co_await check_connection_usable(conn);
}

// The request asks us for data more than once. We only know how to feed one copy
capy::task<> test_request_with_two_copies()
{
    // Setup
    auto conn = co_await establish_connection();

    if (!co_await checked_exec(conn, "CREATE TEMPORARY TABLE copy_in_test (id INT, name TEXT)"))
        co_return;

    request req;
    req.add_simple_query(
        "COPY copy_in_test FROM STDIN;"
        "COPY copy_in_test FROM STDIN"
    );

    capy::test::read_stream input;
    input.provide("1\tone\n");

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);

    BOOST_TEST_EQ(ec, std::error_code(client_errc::incompatible_response_type));

    // The second copy is terminated with a CopyFail, which keeps the connection in sync
    co_await check_connection_usable(conn);
}

// A ReadStream that delivers data for a number of reads, and then fails
// fuse does not allow injecting individual errors
class failing_stream
{
    capy::test::read_stream stream_{{}, 8u};
    int remaining_reads_{1};

public:
    failing_stream() { stream_.provide("1\tone\n"); }

    template <capy::MutableBufferSequence Buffers>
    capy::task<capy::results<std::size_t>> read_some(Buffers buffs)
    {
        if (remaining_reads_-- == 0)
            co_return {stream_error, 0u};
        co_return co_await stream_.read_some(buffs);
    }
};

// The stream fails while we're transferring data
capy::task<> test_stream_error()
{
    // Setup
    auto conn = co_await establish_connection();

    if (!co_await checked_exec(conn, "CREATE TEMPORARY TABLE copy_in_test (id INT, name TEXT)"))
        co_return;

    request req;
    req.add_query("COPY copy_in_test FROM STDIN");

    // The first read succeeds, the second one fails
    failing_stream input;

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);

    // The stream's error is reported. The error that our CopyFail triggered
    // in the server is an echo of this one, so it's not reported instead
    BOOST_TEST_EQ(ec, stream_error);
    BOOST_TEST(diag.message().empty());

    // The copy was aborted, so nothing was committed
    co_await check_copy_rows(conn, {});

    // Aborting a copy is not a protocol error
    co_await check_connection_usable(conn);
}

// A ReadStream that reports EOF in the same read that delivers the last chunk
// of data. The ReadStream contract allows this: a read may complete with
// (ec, n), with n > 0, as long as n < buffer_size(buffers)
class eof_with_data_stream
{
    capy::test::read_stream stream_{{}, 8u};  // max 8 bytes per read

public:
    eof_with_data_stream() { stream_.provide("1\tone\n2\ttwo\n3\tthree\n"); }

    template <capy::MutableBufferSequence Buffers>
    capy::task<capy::results<std::size_t>> read_some(Buffers buffs)
    {
        auto [ec, n] = co_await stream_.read_some(buffs);
        if (ec)
            co_return {ec, n};

        // If we just handed out the last bytes, report EOF right away,
        // instead of waiting for the next read
        co_return {stream_.available() == 0u ? capy::error::eof : std::error_code(), n};
    }
};

// The stream reports EOF together with the last chunk of data.
capy::task<> test_eof_with_data()
{
    // Setup
    auto conn = co_await establish_connection();

    if (!co_await checked_exec(conn, "CREATE TEMPORARY TABLE copy_in_test (id INT, name TEXT)"))
        co_return;

    // Run the copy
    request req;
    req.add_query("COPY copy_in_test FROM STDIN");

    eof_with_data_stream input;

    diagnostics diag;
    auto [ec, rows] = co_await conn.copy_in(req, &input, &diag);
    if (!check_success(ec, diag))
        co_return;

    // The server reports how many rows it copied
    BOOST_TEST_EQ(rows, 3u);

    // No row was dropped
    const row_copy expected[] = {
        {.id = 1, .name = "one"  },
        {.id = 2, .name = "two"  },
        {.id = 3, .name = "three"},
    };
    co_await check_copy_rows(conn, expected);

    co_await check_connection_usable(conn);
}

}  // namespace

int main()
{
    run_coroutine_test(test_success());
    run_coroutine_test(test_success_no_data());

    run_coroutine_test(test_server_rejects_copy());
    run_coroutine_test(test_server_error_mid_copy());
    run_coroutine_test(test_request_cannot_copy());
    run_coroutine_test(test_request_without_copies());
    run_coroutine_test(test_request_with_two_copies());
    run_coroutine_test(test_stream_error());
    run_coroutine_test(test_eof_with_data());

    return boost::report_errors();
}
