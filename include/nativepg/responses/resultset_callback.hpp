//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_RESULTSET_CALLBACK_HPP
#define NATIVEPG_RESULTSET_CALLBACK_HPP

#include <boost/assert.hpp>
#include <boost/mp11/algorithm.hpp>
#include <boost/mp11/tuple.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "nativepg/client_errc.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/field_traits.hpp"
#include "nativepg/field_view.hpp"
#include "nativepg/protocol/describe.hpp"
#include "nativepg/responses/any_request_message.hpp"
#include "nativepg/responses/command_info.hpp"
#include "nativepg/responses/detail/response_utils.hpp"
#include "nativepg/row_traits.hpp"

namespace nativepg {

namespace detail {

// Helpers to interact with row_traits
template <class T>
using row_mappings_t = std::remove_cv_t<decltype(row_traits<T>::mappings)>;

template <class T>
inline constexpr std::size_t row_size_v = std::tuple_size_v<row_mappings_t<T>>;

// Retrieves the I-th field in the given row
template <std::size_t I, class T>
constexpr auto& row_field(T& row)
{
    return std::get<I>(row_traits<T>::mappings).accessor(row);
}

// The C++ type of the I-th field in the row
template <class T, std::size_t I>
using row_field_type_t = std::remove_reference_t<decltype(row_field<I>(std::declval<T&>()))>;

// TODO: we have two impls of this
template <class T>
constexpr auto make_row_name_table()
{
    return boost::mp11::tuple_apply(
        [](const auto&... mappings) {
            return std::array<std::string_view, sizeof...(mappings)>{mappings.name_options.name...};
        },
        row_traits<T>::mappings
    );
}

template <class T>
inline constexpr std::array<std::string_view, row_size_v<T>> row_name_table_v = make_row_name_table<T>();

struct pos_map_entry
{
    // Index within the fields sent by the DB
    std::size_t db_index;

    // The OID of the field's type
    std::int32_t type_oid;

    // The format the DB uses to send the field
    protocol::format_code fmt_code;
};

// TODO: string diagnostic
std::error_code compute_pos_map(
    const protocol::row_description& meta,
    std::span<const std::string_view> name_table,
    std::span<pos_map_entry> output
);

template <row_type T>
struct resultset_callback_impl_by_name
{
    std::array<detail::pos_map_entry, detail::row_size_v<T>> pos_map;
    std::vector<field_view> random_access_data;

    std::error_code on_meta(const protocol::row_description& msg)
    {
        // Compute the row => C++ map
        if (auto ec = detail::compute_pos_map(msg, detail::row_name_table_v<T>, pos_map))
            return ec;

        // Check types
        std::error_code ec;
        boost::mp11::mp_for_each<boost::mp11::mp_iota_c<detail::row_size_v<T>>>([&](auto ic) {
            using FieldType = detail::row_field_type_t<T, decltype(ic)::value>;
            if (!ec)
                ec = field_is_compatible<FieldType>(pos_map[ic].type_oid);
        });
        return ec;
    }

    std::error_code parse_row(const protocol::data_row& msg, T& row)
    {
        // Copy the pointers to the data that we will be using to a random access collection
        random_access_data.assign(msg.columns.begin(), msg.columns.end());

        // Now invoke parse
        std::error_code ec;
        boost::mp11::mp_for_each<boost::mp11::mp_iota_c<detail::row_size_v<T>>>([&](auto ic) {
            if (ec)
                return;
            const detail::pos_map_entry& ent = pos_map[ic];
            const field_view fv = random_access_data.at(ent.db_index);
            ec = field_parse(fv, ent.type_oid, ent.fmt_code, detail::row_field<decltype(ic)::value>(row));
        });

        return ec;
    }
};

template <row_type T>
struct resultset_callback_impl_by_position
{
    inline static constexpr std::size_t num_fields = row_size_v<T>;

    std::array<pos_map_entry, num_fields> entries;  // TODO: de-couple pos map from metadata entries

    std::error_code on_meta(const protocol::row_description& msg)
    {
        // C++ and DB size must match exactly
        if (msg.field_descriptions.size() != num_fields)
            return client_errc::incompatible_row_length;

        // Assign
        auto it = msg.field_descriptions.begin();
        for (std::size_t i = 0u; i < num_fields; ++i, ++it)
        {
            const auto& desc = *it;
            entries[i] = {.db_index = 0u, .type_oid = desc.type_oid, .fmt_code = desc.fmt_code};
        }

        // Check types
        std::error_code ec;
        boost::mp11::mp_for_each<boost::mp11::mp_iota_c<num_fields>>([&](auto ic) {
            using FieldType = detail::row_field_type_t<T, decltype(ic)::value>;
            if (ec)
                return;
            ec = field_is_compatible<FieldType>(entries[ic].type_oid);
        });
        return ec;
    }

    std::error_code parse_row(const protocol::data_row& msg, T& row)
    {
        std::error_code ec;
        auto it = msg.columns.begin();
        boost::mp11::mp_for_each<boost::mp11::mp_iota_c<num_fields>>([&](auto ic) {
            if (ec)
                return;
            const detail::pos_map_entry& ent = entries[ic];
            ec = field_parse(*it++, ent.type_oid, ent.fmt_code, detail::row_field<decltype(ic)::value>(row));
        });

        return ec;
    }
};

}  // namespace detail

// TODO: template argument validation could be better.
//   Concretely, this is the place to validate that all fields are parsable_field

/// Handles a resultset (i.e. a row_description + data_rows + command_complete)
/// by invoking a user-supplied callback
template <row_type T, std::invocable<T&&> Callback>
class resultset_callback_t
{
    enum class state_t
    {
        parsing_meta,
        parsing_data,
        done,
        failed,
    };

    state_t state_{state_t::parsing_meta};
    Callback cb_;
    command_info* info_{};
    std::conditional_t<
        row_traits<T>::map_by == mapping_mode::by_name,
        detail::resultset_callback_impl_by_name<T>,
        detail::resultset_callback_impl_by_position<T>>
        impl_;

    // Metadata
    void on_row_description(const protocol::row_description& msg, extended_error& out_err)
    {
        // State check
        // TODO: this can trigger on multi-queries
        BOOST_ASSERT(state_ == state_t::parsing_meta);

        // Metadata check
        if (auto ec = impl_.on_meta(msg))
        {
            out_err.code = ec;
            state_ = state_t::failed;
            return;  // we will just ignore rows
        }

        // We now expect the rows and the CommandComplete
        state_ = state_t::parsing_data;
    }

    void on_data_row(const protocol::data_row& msg, extended_error& out_err)
    {
        // State check
        // If there was a previous failure, the field descriptions may not be present and
        // it's not safe to parse. We still need to get to the CommandComplete message
        if (state_ == state_t::failed)
            return;
        BOOST_ASSERT(state_ == state_t::parsing_data);

        // TODO: check that data_row has the appropriate size

        // Invoke parse
        // TODO: technically we don't require T to be default-constructible.
        //   Either come up with something or require it.
        T row{};
        if (auto ec = impl_.parse_row(msg, row))
        {
            out_err.code = ec;
            return;
        }

        // Invoke the user-supplied callback
        cb_(std::move(row));

        // We still need the CommandComplete message
    }

    void on_command_complete(const protocol::command_complete& msg)
    {
        // State check
        if (state_ == state_t::failed)
            return;
        BOOST_ASSERT(state_ == state_t::parsing_data);

        // Store info
        if (auto* info = info_)
            detail::from_command_complete(*info, msg);

        // Update state
        state_ = state_t::done;
    }

    void on_portal_suspended()
    {
        // State check
        if (state_ == state_t::failed)
            return;
        BOOST_ASSERT(state_ == state_t::parsing_data);

        // Store info
        if (auto* info = info_)
            info->portal_suspended = true;

        // Update state
        state_ = state_t::done;
    }

public:
    /// TODO: document
    template <std::invocable<T&&> Cb>
    explicit resultset_callback_t(Cb&& cb, command_info* out_info = nullptr)
        : cb_(std::forward<Cb>(cb)), info_(out_info)
    {
    }

    /// TODO: document
    handler_setup_result setup(const request& req, std::size_t offset)
    {
        state_ = state_t::parsing_meta;
        if (info_)
            detail::reset_info(*info_);
        return detail::resultset_setup(req, offset);
    }

    /// TODO: document
    void on_message(const any_request_message& msg, std::size_t, extended_error& err)
    {
        using kind = any_request_message::kind;

        switch (msg.type())
        {
            // If the server sends an error, store it.
            // We know this is the last message in the sequence.
            case kind::error_response: detail::store_error(msg.get_error_response(), err); break;

            // Ignore messages that may or may not appear
            case kind::parse_complete:
            case kind::bind_complete: break;

            // Messages that we always expect
            case kind::row_description: on_row_description(msg.get_row_description(), err); break;
            case kind::data_row: on_data_row(msg.get_data_row(), err); break;
            case kind::command_complete: on_command_complete(msg.get_command_complete()); break;
            case kind::portal_suspended: on_portal_suspended(); break;

            // If any of the messages we expect was skipped due to a previous error,
            // that's an error
            case kind::message_skipped: err.code = client_errc::step_skipped; break;

            // We shouldn't get any unexpected messages
            default:
                err.code = client_errc::incompatible_response_type;  // just in case
                BOOST_ASSERT(false);
                break;
        }
    }
};

/// Helper to create resultset callbacks
template <row_type T, std::invocable<T&&> Callback>
auto resultset_callback(Callback&& cb, command_info* info = nullptr)
{
    return resultset_callback_t<T, std::decay_t<Callback>>{std::forward<Callback>(cb), info};
}

}  // namespace nativepg

#endif
