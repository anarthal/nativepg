//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/charconv/from_chars.hpp>
#include <boost/charconv/limits.hpp>
#include <boost/endian/conversion.hpp>
#include <boost/throw_exception.hpp>

#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <vector>

#include "nativepg/client_errc.hpp"
#include "nativepg/field_view.hpp"
#include "nativepg/protocol/any_backend_message.hpp"
#include "nativepg/protocol/async.hpp"
#include "nativepg/protocol/bind.hpp"
#include "nativepg/protocol/cancel_request.hpp"
#include "nativepg/protocol/close.hpp"
#include "nativepg/protocol/command_complete.hpp"
#include "nativepg/protocol/command_complete_tag.hpp"
#include "nativepg/protocol/common.hpp"
#include "nativepg/protocol/copy.hpp"
#include "nativepg/protocol/data_row.hpp"
#include "nativepg/protocol/describe.hpp"
#include "nativepg/protocol/detail/serialization_context.hpp"
#include "nativepg/protocol/execute.hpp"
#include "nativepg/protocol/flush.hpp"
#include "nativepg/protocol/format_codes.hpp"
#include "nativepg/protocol/header.hpp"
#include "nativepg/protocol/notice_error.hpp"
#include "nativepg/protocol/parse.hpp"
#include "nativepg/protocol/parse_message.hpp"
#include "nativepg/protocol/query.hpp"
#include "nativepg/protocol/ready_for_query.hpp"
#include "nativepg/protocol/startup.hpp"
#include "nativepg/protocol/sync.hpp"
#include "nativepg/protocol/terminate.hpp"
#include "parse_context.hpp"

using namespace nativepg::protocol;
using namespace std::string_view_literals;

namespace {

enum class backend_message_type : char
{
    authentication_request = 'R',
    backend_key_data = 'K',
    bind_complete = '2',
    close_complete = '3',
    command_complete = 'C',
    copy_data = 'd',
    copy_done = 'c',
    copy_in_response = 'G',
    copy_out_response = 'H',
    copy_both_response = 'W',
    data_row = 'D',
    empty_query_response = 'I',
    error_response = 'E',
    negotiate_protocol_version = 'v',
    no_data = 'n',
    notice_response = 'N',
    notification_response = 'A',
    parameter_description = 't',
    parameter_status = 'S',
    parse_complete = '1',
    portal_suspended = 's',
    ready_for_query = 'Z',
    row_description = 'T',
};

enum class authentication_message_type : std::int32_t
{
    ok = 0,
    kerberos_v5 = 2,
    cleartext_password = 3,
    md5_password = 5,
    gss = 7,
    gss_continue = 8,
    sspi = 9,
    sasl = 10,
    sasl_continue = 11,
    sasl_final = 12,
};

template <class MessageType>
std::error_code parse_any_message_impl(std::span<const unsigned char> from, any_backend_message& to)
{
    MessageType res;
    auto ec = nativepg::protocol::parse(from, res);
    if (ec)
        return ec;
    to = res;
    return {};
}

std::error_code parse_authentication_request(std::span<const unsigned char> from, any_backend_message& to)
{
    // Get the authentication request type code
    if (from.size() < 4u)
        return nativepg::client_errc::incomplete_message;
    auto type = static_cast<authentication_message_type>(boost::endian::load_big_s32(from.data()));
    from = from.subspan(4);

    // Parse
    switch (type)
    {
        case authentication_message_type::ok: return parse_any_message_impl<authentication_ok>(from, to);
        case authentication_message_type::kerberos_v5:
            return parse_any_message_impl<authentication_kerberos_v5>(from, to);
        case authentication_message_type::cleartext_password:
            return parse_any_message_impl<authentication_cleartext_password>(from, to);
        case authentication_message_type::md5_password:
            return parse_any_message_impl<authentication_md5_password>(from, to);
        case authentication_message_type::gss: return parse_any_message_impl<authentication_gss>(from, to);
        case authentication_message_type::gss_continue:
            return parse_any_message_impl<authentication_gss_continue>(from, to);
        case authentication_message_type::sspi: return parse_any_message_impl<authentication_sspi>(from, to);
        case authentication_message_type::sasl: return parse_any_message_impl<authentication_sasl>(from, to);
        case authentication_message_type::sasl_continue:
            return parse_any_message_impl<authentication_sasl_continue>(from, to);
        case authentication_message_type::sasl_final:
            return parse_any_message_impl<authentication_sasl_final>(from, to);
        default: return nativepg::client_errc::protocol_value_error;
    }
}

// https://www.postgresql.org/docs/current/protocol-error-fields.html
enum class error_field_type : unsigned char
{
    severity_i18n = 'S',
    severity = 'V',
    sqlstate = 'C',
    message = 'M',
    detail = 'D',
    hint = 'H',
    position = 'P',
    internal_position = 'p',
    internal_query = 'q',
    where = 'W',
    schema_name = 's',
    table_name = 't',
    column_name = 'c',
    data_type_name = 'd',
    constraint_name = 'n',
    file_name = 'F',
    line_number = 'L',
    routine = 'R',
};

void populate_field(detail::parse_context& ctx, error_field_type type, error_notice_fields& to)
{
    switch (type)
    {
        case error_field_type::severity_i18n: to.localized_severity = ctx.get_string(); break;
        case error_field_type::severity: to.severity = ctx.get_string(); break;
        case error_field_type::sqlstate: to.sqlstate = ctx.get_string(); break;
        case error_field_type::message: to.message = ctx.get_string(); break;
        case error_field_type::detail: to.detail = ctx.get_string(); break;
        case error_field_type::hint: to.hint = ctx.get_string(); break;
        case error_field_type::position: to.position = ctx.get_string(); break;
        case error_field_type::internal_position: to.internal_position = ctx.get_string(); break;
        case error_field_type::internal_query: to.internal_query = ctx.get_string(); break;
        case error_field_type::where: to.where = ctx.get_string(); break;
        case error_field_type::schema_name: to.schema_name = ctx.get_string(); break;
        case error_field_type::table_name: to.table_name = ctx.get_string(); break;
        case error_field_type::column_name: to.column_name = ctx.get_string(); break;
        case error_field_type::data_type_name: to.data_type_name = ctx.get_string(); break;
        case error_field_type::constraint_name: to.constraint_name = ctx.get_string(); break;
        case error_field_type::file_name: to.file_name = ctx.get_string(); break;
        case error_field_type::line_number: to.line_number = ctx.get_string(); break;
        case error_field_type::routine: to.routine = ctx.get_string(); break;
        default: break;  // Intentionally ignore unknown fields
    }
}

// Shared between errors and notices
std::error_code parse_error_notice(std::span<const unsigned char> data, error_notice_fields& to)
{
    detail::parse_context ctx(data);

    // A collection of fields, with a 1 byte header stating the field meaning, followed by a string.
    // Terminated by a NULL byte.
    while (true)
    {
        // Get the type byte. On error, this returns 0, which is OK
        unsigned char type_byte = ctx.get_byte();
        if (type_byte == 0u)
            break;
        auto field_type = static_cast<error_field_type>(type_byte);

        // Populate the relevant field
        populate_field(ctx, field_type, to);
    }

    return ctx.check();
}

bool is_valid_status(transaction_status v)
{
    switch (v)
    {
        case transaction_status::idle:
        case transaction_status::in_transaction:
        case transaction_status::failed: return true;
        default: return false;
    }
}

bool is_valid_format_code(format_code v)
{
    switch (v)
    {
        case format_code::text:
        case format_code::binary: return true;
        default: return false;
    }
}

// The size of the fixed-length fields in a field description of a RowDescription message
constexpr std::size_t field_description_fixed_size = 18u;

// Like format_code, but only in 1 byte. Used in copy messages
enum class overall_format_code : std::uint8_t
{
    text = 0,
    binary = 1,
};

bool is_valid_format_code(overall_format_code v)
{
    switch (v)
    {
        case overall_format_code::text:
        case overall_format_code::binary: return true;
        default: return false;
    }
}

// Shared between copy_in_response, copy_out_response, copy_both_response
std::error_code parse_copy_response(
    std::span<const unsigned char> data,
    format_code& overall_code_output,
    random_access_parsing_view<format_code>& fmt_codes_output
)
{
    detail::parse_context ctx(data);

    // Overall format code
    auto overall_code = static_cast<overall_format_code>(ctx.get_byte());
    if (!is_valid_format_code(overall_code))
    {
        ctx.add_error(nativepg::client_errc::protocol_value_error);
        return ctx.check();
    }

    // If the overall format is text, subsequent codes should be text, too.
    const bool should_be_text = overall_code == overall_format_code::text;

    // Number of format codes
    auto num_items = static_cast<std::size_t>(ctx.get_nonnegative_integral<std::int16_t>());

    // Individual format codes start here
    const auto* fmt_codes_first = ctx.first();

    // Check each code
    for (std::size_t i = 0; i < num_items; ++i)
    {
        auto code = static_cast<format_code>(ctx.get_integral<std::int16_t>());
        if ((should_be_text && code != format_code::text) || !is_valid_format_code(code))
            ctx.add_error(nativepg::client_errc::protocol_value_error);
    }

    // Populate the response
    overall_code_output = static_cast<format_code>(static_cast<std::int16_t>(overall_code));
    fmt_codes_output = {fmt_codes_first, num_items};

    return ctx.check();
}

// For messages that only have a header
std::error_code serialize_header_only(char header, std::vector<unsigned char>& to)
{
    std::array<unsigned char, 5u> buff;
    [[maybe_unused]] auto ec = serialize_header({static_cast<unsigned char>(header), 0u}, buff);
    BOOST_ASSERT(!ec);
    to.insert(to.end(), buff.begin(), buff.end());
    return {};
}

}  // namespace

void nativepg::protocol::detail::at_range_check(std::size_t i, std::size_t collection_size)
{
    if (i >= collection_size)
        BOOST_THROW_EXCEPTION(std::out_of_range("random_access_parsing_view::at"));
}

std::error_code nativepg::protocol::serialize_header(
    const message_header& header,
    std::span<unsigned char, 5u> to
)
{
    // Range check the length. It should fit an int32, counting the 4 extra bytes in the length field
    constexpr std::int32_t max_size = (std::numeric_limits<std::int32_t>::max)() - 4u;
    if (header.size > max_size)
        return client_errc::value_too_big;

    // Message type
    to[0] = header.type;

    // Length
    boost::endian::store_big_s32(to.data() + 1, static_cast<std::int32_t>(header.size + 4u));

    // Done
    return {};
}

std::error_code nativepg::protocol::parse_header(std::span<const unsigned char, 5> from, message_header& to)
{
    // Deserialize individual fields
    unsigned char msg_type = from[0];
    auto size = boost::endian::load_big_s32(from.data() + 1u);

    // Range check the length. The actual length (4 bytes) is included in this count
    if (size < 4)
        return client_errc::protocol_value_error;

    // Done
    to = {msg_type, size};
    return {};
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, backend_key_data& to)
{
    detail::parse_context ctx(data);
    to.process_id = ctx.get_integral<std::int32_t>();
    to.secret_key = ctx.get_integral<std::int32_t>();
    return ctx.check();
}

std::error_code nativepg::protocol::parse(
    std::span<const unsigned char> data,
    authentication_md5_password& to
)
{
    detail::parse_context ctx(data);
    to.salt = ctx.get_byte_array<4>();
    return ctx.check();
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, authentication_sasl& to)
{
    detail::parse_context ctx(data);

    // This is a list of strings, terminated by a NULL byte (that is, an empty string).
    // Strings start here
    const unsigned char* mechanisms_first = ctx.first();

    // On error, get_string returns an empty string, so this is safe
    std::size_t num_items = 0u;
    while (!ctx.get_string().empty())
        ++num_items;

    // Strings end in the NULL byte - that is, one byte before what we are now.
    // The check avoids UB in case of empty messages
    const auto* current = ctx.first();
    const unsigned char* mechanisms_last = current > mechanisms_first ? current - 1 : current;

    // Set the output value
    to.mechanisms = {
        num_items,
        {mechanisms_first, mechanisms_last}
    };

    // Done
    return ctx.check();
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, command_complete& to)
{
    detail::parse_context ctx(data);
    to.tag = ctx.get_string();
    return ctx.check();
}

format_code nativepg::protocol::detail::random_access_traits<format_code>::dereference(
    const unsigned char* data
)
{
    return static_cast<format_code>(unchecked_get_integral<std::int16_t>(data));
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, copy_in_response& to)
{
    return parse_copy_response(data, to.overall_fmt_code, to.fmt_codes);
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, copy_out_response& to)
{
    return parse_copy_response(data, to.overall_fmt_code, to.fmt_codes);
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, copy_both_response& to)
{
    return parse_copy_response(data, to.overall_fmt_code, to.fmt_codes);
}

// Each field is: Int32 size + Byte<n>
nativepg::field_view nativepg::protocol::detail::forward_traits<nativepg::field_view>::dereference(
    const unsigned char* data
)
{
    auto size = boost::endian::load_big_s32(data);
    if (size == -1)
        return {};
    return std::span<const unsigned char>(data + 4u, static_cast<std::size_t>(size));
}

const unsigned char* nativepg::protocol::detail::forward_traits<nativepg::field_view>::advance(
    const unsigned char* data
)
{
    auto size = boost::endian::load_big_s32(data);
    return data + 4u + (size > 0 ? size : 0);
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, data_row& to)
{
    detail::parse_context ctx(data);

    // Get the number of columns
    auto num_columns = static_cast<std::size_t>(ctx.get_nonnegative_integral<std::int16_t>());

    // The values start here, record it
    const auto* values_begin = ctx.first();

    // Iterate over all columns to check if there's any error
    for (std::size_t i = 0u; i < num_columns; ++i)
    {
        // Size of the column value
        auto value_size = ctx.get_integral<std::int32_t>();

        // -1 means NULL
        if (value_size == -1)
            continue;

        // Otherwise, the value should be positive, and indicates the value's length
        if (value_size >= 0)
            ctx.check_size_and_advance(value_size);
        else
            ctx.add_error(client_errc::protocol_value_error);
    }

    // The values end here
    const auto* values_end = ctx.first();

    // Set the output value
    to.columns = forward_parsing_view<nativepg::field_view>(num_columns, {values_begin, values_end});

    // Done
    return ctx.check();
}

std::string_view nativepg::protocol::detail::forward_traits<std::string_view>::dereference(
    const unsigned char* data
)
{
    return detail::unchecked_get_string(data);
}

const unsigned char* nativepg::protocol::detail::forward_traits<std::string_view>::advance(
    const unsigned char* data
)
{
    detail::unchecked_get_string(data);
    return data;
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, negotiate_protocol_version& to)
{
    detail::parse_context ctx(data);

    // Minor version
    to.minor_version = ctx.get_nonnegative_integral<std::int32_t>();

    // Number of options
    auto num_ops = static_cast<std::size_t>(ctx.get_nonnegative_integral<std::int32_t>());

    // This is where strings begin
    const auto* opts_first = ctx.first();

    // Check that all strings are well-formed
    for (std::size_t i = 0u; i < num_ops; ++i)
        ctx.get_string();

    // Strings end here
    const auto* opts_last = ctx.first();

    // Set output
    to.non_recognized_options = {
        num_ops,
        {opts_first, opts_last}
    };

    return ctx.check();
}

std::optional<std::size_t> nativepg::protocol::error_notice_fields::parsed_line_number() const
{
    // If we received no string field, return nothing
    if (!line_number.has_value())
        return {};

    // Attempt to parse the value, return nothing on error
    std::size_t res = 0u;
    const char* first = line_number->data();
    const char* last = first + line_number->size();
    auto result = boost::charconv::from_chars(first, last, res);
    if (result.ec != std::errc() || result.ptr != last)
        return {};
    return res;
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, error_response& to)
{
    return parse_error_notice(data, to);
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, notice_response& to)
{
    return parse_error_notice(data, to);
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, notification_response& to)
{
    detail::parse_context ctx(data);
    to.process_id = ctx.get_integral<std::int32_t>();
    to.channel_name = ctx.get_string();
    to.payload = ctx.get_string();
    return ctx.check();
}

std::int32_t nativepg::protocol::detail::random_access_traits<std::int32_t>::dereference(
    const unsigned char* ptr
)
{
    return boost::endian::load_big_s32(ptr);
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, parameter_description&)
{
    detail::parse_context ctx(data);

    // Get the number of parameters (Int16)
    auto num_params = static_cast<std::size_t>(ctx.get_nonnegative_integral<std::int16_t>());

    // Check that there is space for all the parameters (an Int32 for each parameter).
    // No need to deserialize them, since ints can't fail deserialization.
    // num_params*4 can't overflow in this context AFAIK
    ctx.check_size_and_advance(num_params * 4u);

    // Done
    return ctx.check();
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, parameter_status& to)
{
    detail::parse_context ctx(data);
    to.name = ctx.get_string();
    to.value = ctx.get_string();
    return ctx.check();
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, ready_for_query& to)
{
    detail::parse_context ctx(data);

    // The status is one byte. Get it and check that what we got is one of the valid values.
    // On error, returns a zero byte, which is not valid, either
    auto status = static_cast<transaction_status>(ctx.get_byte());
    if (!is_valid_status(status))
    {
        ctx.add_error(client_errc::protocol_value_error);
    }
    to.status = status;

    return ctx.check();
}

nativepg::protocol::field_description nativepg::protocol::detail::forward_traits<
    field_description>::dereference(const unsigned char* data)
{
    // Evaluation order of initializers is well defined
    return {
        detail::unchecked_get_string(data),                  // name
        detail::unchecked_get_integral<std::int32_t>(data),  // table_oid
        detail::unchecked_get_integral<std::int16_t>(data),  // column_attribute
        detail::unchecked_get_integral<std::int32_t>(data),  // type_oid
        detail::unchecked_get_integral<std::int16_t>(data),  // type_length
        detail::unchecked_get_integral<std::int32_t>(data),  // type_modifier
        static_cast<format_code>(detail::unchecked_get_integral<std::int16_t>(data)),
    };
}

const unsigned char* nativepg::protocol::detail::forward_traits<field_description>::advance(
    const unsigned char* data
)
{
    // The string is the only variable-size item. Skip it
    detail::unchecked_get_string(data);

    // Skip the fixed fields
    return data + field_description_fixed_size;
}

std::error_code nativepg::protocol::parse(std::span<const unsigned char> data, row_description& to)
{
    detail::parse_context ctx(data);

    // Get the number of items (Int16)
    auto num_items = static_cast<std::size_t>(ctx.get_nonnegative_integral<std::int16_t>());

    // Message to pass to the forward parsing collection starts here
    const auto* data_first = ctx.first();

    // Iterate over all items to check that the format is valid
    for (std::size_t i = 0u; i < num_items; ++i)
    {
        // The name (string) is variable size, so we must get it
        ctx.get_string();

        // We don't need to check the validity of fixed fields, since they are integrals.
        // Stop before the format code field, which needs to be checked
        ctx.check_size_and_advance(field_description_fixed_size - 2u);

        // Check that the format code is known
        auto fmt_code = static_cast<format_code>(ctx.get_integral<std::int16_t>());
        if (!is_valid_format_code(fmt_code))
            ctx.add_error(client_errc::protocol_value_error);
    }

    // Message to pass to the forward parsing collection ends here
    const auto* data_last = ctx.first();
    to.field_descriptions = {
        num_items,
        {data_first, data_last}
    };

    // Done
    return ctx.check();
}

std::error_code nativepg::protocol::parse_any_message(
    std::uint8_t message_type,
    std::span<const unsigned char> data,
    any_backend_message& to
)
{
    // Cast the message type
    auto t = static_cast<backend_message_type>(message_type);

    switch (t)
    {
        case backend_message_type::authentication_request: return parse_authentication_request(data, to);
        case backend_message_type::backend_key_data:
            return parse_any_message_impl<backend_key_data>(data, to);
        case backend_message_type::bind_complete: return parse_any_message_impl<bind_complete>(data, to);
        case backend_message_type::close_complete: return parse_any_message_impl<close_complete>(data, to);
        case backend_message_type::command_complete:
            return parse_any_message_impl<command_complete>(data, to);
        case backend_message_type::copy_data: return parse_any_message_impl<copy_data>(data, to);
        case backend_message_type::copy_done: return parse_any_message_impl<copy_done>(data, to);
        case backend_message_type::copy_in_response:
            return parse_any_message_impl<copy_in_response>(data, to);
        case backend_message_type::copy_out_response:
            return parse_any_message_impl<copy_out_response>(data, to);
        case backend_message_type::copy_both_response:
            return parse_any_message_impl<copy_both_response>(data, to);
        case backend_message_type::data_row: return parse_any_message_impl<data_row>(data, to);
        case backend_message_type::empty_query_response:
            return parse_any_message_impl<empty_query_response>(data, to);
        case backend_message_type::error_response: return parse_any_message_impl<error_response>(data, to);
        case backend_message_type::negotiate_protocol_version:
            return parse_any_message_impl<negotiate_protocol_version>(data, to);
        case backend_message_type::no_data: return parse_any_message_impl<no_data>(data, to);
        case backend_message_type::notice_response: return parse_any_message_impl<notice_response>(data, to);
        case backend_message_type::notification_response:
            return parse_any_message_impl<notification_response>(data, to);
        case backend_message_type::parameter_description:
            return parse_any_message_impl<parameter_description>(data, to);
        case backend_message_type::parameter_status:
            return parse_any_message_impl<parameter_status>(data, to);
        case backend_message_type::parse_complete: return parse_any_message_impl<parse_complete>(data, to);
        case backend_message_type::portal_suspended:
            return parse_any_message_impl<portal_suspended>(data, to);
        case backend_message_type::ready_for_query: return parse_any_message_impl<ready_for_query>(data, to);
        case backend_message_type::row_description: return parse_any_message_impl<row_description>(data, to);
        default: return nativepg::client_errc::protocol_value_error;
    }
}

void nativepg::protocol::any_backend_message::throw_invalid_argument()
{
    BOOST_THROW_EXCEPTION(std::invalid_argument("any_backend_message: kind mismatch"));
}

void nativepg::protocol::format_codes::throw_invalid_argument()
{
    BOOST_THROW_EXCEPTION(std::invalid_argument("format_codes: kind mismatch"));
}

namespace {

void serialize_fmt_codes(const format_codes& fmt_codes, detail::serialization_context& ctx)
{
    switch (fmt_codes.type())
    {
        case format_codes::kind::all_text: ctx.add_integral(static_cast<std::int16_t>(0u)); break;
        case format_codes::kind::all_binary:
            ctx.add_integral(static_cast<std::int16_t>(1u));
            ctx.add_integral(static_cast<std::int16_t>(1u));
            break;
        case format_codes::kind::list:
        {
            const auto codes = fmt_codes.get_list();

            // Size check
            if (codes.size() > (std::numeric_limits<std::int16_t>::max)())
            {
                ctx.add_error(nativepg::client_errc::value_too_big);
                break;
            }

            ctx.add_integral(static_cast<std::int16_t>(codes.size()));
            for (auto c : codes)
                ctx.add_integral(static_cast<std::int16_t>(c));
            break;
        }
    }
}

// Retrieves the format code to apply to the parameter at the given index.
// Precondition: if codes is a list, idx is in range.
static format_code format_code_for(format_codes codes, std::size_t idx)
{
    switch (codes.type())
    {
        case format_codes::kind::all_text: return format_code::text;
        case format_codes::kind::all_binary: return format_code::binary;
        case format_codes::kind::list:
            BOOST_ASSERT(idx < codes.get_list().size());
            return codes.get_list()[idx];
        default: BOOST_ASSERT(false); return format_code::text;
    }
}

void serialize_params(
    std::span<const serializable_ref> params,
    format_codes codes,
    detail::serialization_context& ctx,
    const nativepg::context& user_ctx
)
{
    // Number of parameters
    if (params.size() > (std::numeric_limits<std::int16_t>::max)())
    {
        ctx.add_error(nativepg::client_errc::value_too_big);
        return;
    }
    ctx.add_integral(static_cast<std::int16_t>(params.size()));

    // Each parameter is an Int32 size, followed by that many bytes.
    // A size of -1 means NULL, and is followed by no bytes at all
    auto& buffer = ctx.buffer();
    for (std::size_t i = 0; i < params.size(); ++i)
    {
        // Allocate space for the size, which is not known until the value has been serialized
        const std::size_t size_offset = buffer.size();
        ctx.add_bytes(std::array<unsigned char, 4>{});

        // Serialize the value
        if (auto ec = params[i](format_code_for(codes, i), buffer, user_ctx))
        {
            // This is not a failure, but the parameter stating that it's a SQL NULL.
            // Discard anything it may have written and encode it as a -1 size
            if (ec == nativepg::client_errc::serialize_null)
            {
                buffer.resize(size_offset);
                ctx.add_integral(static_cast<std::int32_t>(-1));
                continue;
            }

            ctx.add_error(ec);
            return;
        }

        // Compute the size of what the callback added
        const std::size_t param_size = buffer.size() - size_offset - 4u;
        if (param_size > (std::numeric_limits<std::int32_t>::max)())
        {
            ctx.add_error(nativepg::client_errc::value_too_big);
            return;
        }

        // Write the size. Note that the buffer may have been reallocated by the callback
        boost::endian::store_big_s32(buffer.data() + size_offset, static_cast<std::int32_t>(param_size));
    }
}

}  // namespace

std::error_code nativepg::protocol::serialize(
    const bind& msg,
    std::vector<unsigned char>& to,
    const nativepg::context& user_ctx
)
{
    // Are the passed format codes compatible with the parameters?
    if (msg.parameter_fmt_codes.type() == format_codes::kind::list &&
        msg.parameter_fmt_codes.get_list().size() != msg.parameters.size())
    {
        return client_errc::num_format_codes_mismatch;
    }

    detail::serialization_context ctx(to);

    // Header
    ctx.add_header('B');

    // Portal and statement name
    ctx.add_string(msg.portal_name);
    ctx.add_string(msg.statement_name);

    // Parameter format codes
    serialize_fmt_codes(msg.parameter_fmt_codes, ctx);

    // Serialize the parameters
    serialize_params(msg.parameters, msg.parameter_fmt_codes, ctx, user_ctx);

    // Result format codes
    serialize_fmt_codes(msg.result_fmt_codes, ctx);

    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(const describe& msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // Header
    ctx.add_header('D');

    // Contents
    ctx.add_byte(static_cast<unsigned char>(msg.type));
    ctx.add_string(msg.name);

    // Done
    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(const close& msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // Header
    ctx.add_header('C');

    // Contents
    ctx.add_byte(static_cast<unsigned char>(msg.type));
    ctx.add_string(msg.name);

    // Done
    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(const parse_t& msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // Header
    ctx.add_header('P');

    // Fixed fields
    ctx.add_string(msg.statement_name);
    ctx.add_string(msg.query);

    // Parameter types
    if (msg.parameter_type_oids.size() > (std::numeric_limits<std::int16_t>::max)())
    {
        ctx.add_error(client_errc::value_too_big);
        return ctx.error();
    }
    ctx.add_integral(static_cast<std::int16_t>(msg.parameter_type_oids.size()));
    for (auto code : msg.parameter_type_oids)
        ctx.add_integral(code);

    // Done
    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(const copy_fail& msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // Header
    ctx.add_header('f');

    // Fields
    ctx.add_string(msg.error_message);

    // Done
    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(copy_done, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);
    ctx.add_header('c');
    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(const execute& msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // Header
    ctx.add_header('E');

    // Fields
    ctx.add_string(msg.portal_name);
    ctx.add_integral(msg.max_num_rows);

    // Done
    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(flush, std::vector<unsigned char>& to)
{
    return serialize_header_only('H', to);
}

std::error_code nativepg::protocol::serialize(sync, std::vector<unsigned char>& to)
{
    return serialize_header_only('S', to);
}

std::error_code nativepg::protocol::serialize(terminate, std::vector<unsigned char>& to)
{
    return serialize_header_only('X', to);
}

std::error_code nativepg::protocol::serialize(const password& msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);
    ctx.add_header('p');
    ctx.add_string(msg.password);
    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(const startup_message& msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // This message does not have a message type, but it does have a length.
    // Allocate space for the length
    auto length_offset = to.size();
    ctx.add_bytes(std::array<unsigned char, 4>{});

    // The protocol version number. The most significant 16 bits are the major version number (3 for the
    // protocol described here). The least significant 16 bits are the minor version number (0 for the
    // protocol described here).
    ctx.add_integral(std::int32_t(196608));

    // Username
    ctx.add_string("user");
    ctx.add_string(msg.user);

    // Database, if present
    if (msg.database.has_value())
    {
        ctx.add_string("database");
        ctx.add_string(*msg.database);
    }

    // Rest of params
    for (auto param : msg.params)
    {
        ctx.add_string(param.first);
        ctx.add_string(param.second);
    }

    // Terminator
    ctx.add_byte(0);

    // Calculate the message length
    BOOST_ASSERT(to.size() >= length_offset + 4);
    auto msg_length = to.size() - length_offset;

    // Range check
    if (msg_length > (std::numeric_limits<std::int32_t>::max)())
        ctx.add_error(client_errc::value_too_big);

    // Check for errors
    auto err = ctx.error();
    if (err)
        return err;

    // If everything was OK, set the message length
    boost::endian::store_big_s32(to.data() + length_offset, static_cast<std::int32_t>(msg_length));

    // Done
    return {};
}

std::error_code nativepg::protocol::serialize(const cancel_request& msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // The message has no type code. It has a length, but it's constant
    ctx.add_integral(static_cast<std::int32_t>(16));        // length
    ctx.add_integral(static_cast<std::int32_t>(80877102));  // cancel request code
    ctx.add_integral(msg.process_id);
    ctx.add_integral(msg.secret_key);

    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(ssl_request, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // The message has no type code and no length
    ctx.add_integral(std::int32_t(80877103));

    return ctx.finalize_message();
}

std::error_code nativepg::protocol::serialize(query msg, std::vector<unsigned char>& to)
{
    detail::serialization_context ctx(to);

    // Header
    ctx.add_header('Q');

    // Query
    ctx.add_string(msg.query);

    // Done
    return ctx.finalize_message();
}

parse_message_result nativepg::protocol::parse_message(std::span<const unsigned char> data)
{
    // See if we have space for the header
    if (data.size() < 5u)
        return {client_errc::needs_more, {}, 5u - data.size()};

    // Load the header
    message_header header;
    if (auto ec = parse_header(std::span<const unsigned char, 5>(data), header))
        return {ec};

    // See if we have space for the body
    // The length in the header is the entire message's length, counting
    // the header length but not the type byte
    const auto required_size = static_cast<std::size_t>(header.size + 1u);
    if (data.size() < required_size)
        return {client_errc::needs_more, {}, required_size - data.size()};

    // Parse the body
    any_backend_message msg;
    if (auto ec = parse_any_message(header.type, data.subspan(5u, required_size - 5u), msg))
        return {ec};

    // Done
    return {{}, msg, required_size};
}

// Gets how many bytes we're missing to have a complete message in data.
// This function should be called iteratively until it returns 0.
std::size_t nativepg::protocol::message_missing_bytes(std::span<const unsigned char> data)
{
    // See if we have space for the header
    if (data.size() < 5u)
        return 5u - data.size();

    // Load the header
    message_header header;
    if (auto ec = parse_header(std::span<const unsigned char, 5>(data), header))
        return 0u;  // Signal errors as complete. Message parsing will find them out

    // See if we have space for the body
    // The length in the header is the entire message's length, counting
    // the header length but not the type byte
    const auto required_size = static_cast<std::size_t>(header.size + 1u);
    if (data.size() < required_size)
        return required_size - data.size();

    // We have enough data
    return 0u;
}

static constexpr const char* skip_prefix(std::string_view tag, std::string_view prefix)
{
    if (tag.starts_with(prefix))
        return tag.data() + prefix.size();
    return nullptr;
}

static std::error_code parse_affected_rows(
    const char* p,
    const char* end,
    std::optional<std::uint64_t>& output
)
{
    std::uint64_t num;
    auto [ptr, ec] = std::from_chars(p, end, num);
    if (ec != std::errc{})
        return std::make_error_code(ec);
    if (ptr != end)
        return nativepg::client_errc::extra_bytes;
    output = num;
    return {};
}

std::error_code nativepg::protocol::parse_command_complete_tag(
    std::string_view tag,
    std::optional<std::uint64_t>& output
)
{
    // From the spec
    // https://www.postgresql.org/docs/current/protocol-message-formats.html#PROTOCOL-MESSAGE-FORMATS-COMMANDCOMPLETE:
    //   For an INSERT command, the tag is INSERT oid rows, where rows is the number of rows inserted. oid
    //     used to be the object ID of the inserted row if rows was 1 and the target table had OIDs, but OIDs
    //     system columns are not supported anymore; therefore oid is always 0.
    //   For a DELETE command, the tag is DELETE rows where rows is the number of rows deleted.
    //   For an UPDATE command, the tag is UPDATE rows where rows is the number of rows updated.
    //   For a MERGE command, the tag is MERGE rows where rows is the number of rows inserted, updated, or
    //     deleted.
    //   For a SELECT or CREATE TABLE AS command, the tag is SELECT rows where rows is the number of rows
    //     retrieved.
    //   For a MOVE command, the tag is MOVE rows where rows is the number of rows the cursor's position has
    //     been changed by.
    //   For a FETCH command, the tag is FETCH rows where rows is the number of rows that have been retrieved
    //     from the cursor.
    //   For a COPY command, the tag is COPY rows where rows is the number of rows copied. (Note: the row
    //     count appears only in PostgreSQL 8.2 and later.)

    output.reset();

    if (const char* p = skip_prefix(tag, "INSERT"))
    {
        const char* end = tag.data() + tag.size();

        // Skip whitespace
        if (p == end)
            return client_errc::incomplete_message;
        if (*p++ != ' ')
            return {};  // not the command we're looking for

        // Skip the OID
        while (true)
        {
            if (p == end)
                return client_errc::incomplete_message;
            if (*p++ == ' ')
                break;
        }

        // Parse the affected rows
        return parse_affected_rows(p, end, output);
    }
    else if (
        (p = skip_prefix(tag, "DELETE")) || (p = skip_prefix(tag, "UPDATE")) ||
        (p = skip_prefix(tag, "MERGE")) || (p = skip_prefix(tag, "SELECT")) ||
        (p = skip_prefix(tag, "MOVE")) || (p = skip_prefix(tag, "FETCH")) || (p = skip_prefix(tag, "COPY"))
    )
    {
        const char* end = tag.data() + tag.size();

        // Skip whitespace
        if (p == end)
            return client_errc::incomplete_message;
        if (*p++ != ' ')
            return {};  // not the command we're looking for

        return parse_affected_rows(p, end, output);
    }
    else
    {
        return {};
    }
}
