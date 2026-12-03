//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_CHECK_HPP
#define NATIVEPG_CHECK_HPP

#include "nativepg/extended_error.hpp"
#include "nativepg/responses/detail/response_utils.hpp"
#include "nativepg/responses/response_handler.hpp"

namespace nativepg {

/// A response type that checks that no operation resulted in an error
class check
{
public:
    /// TODO: document
    check() = default;

    /// TODO: document
    handler_setup_result setup(const request& req, std::size_t) { return req.messages().size(); }

    /// TODO: document
    void on_message(const any_request_message& msg, std::size_t, extended_error& err)
    {
        detail::maybe_store_error(msg, err);
    }
};

/// A response type that checks that a single resultset didn't
/// produce an error, skipping any produced rows.
/// May output a command_info structure containing data like affected rows
class check_execute
{
    command_info* info_{};

public:
    /// TODO: document
    check_execute() = default;

    /// TODO: document
    check_execute(command_info& info) noexcept : info_(&info) {}

    /// TODO: document
    handler_setup_result setup(const request& req, std::size_t offset)
    {
        if (info_)
            detail::reset_info(*info_);
        return detail::resultset_setup(req, offset);
    }

    /// TODO: document
    void on_message(const any_request_message& msg, std::size_t, extended_error& err);
};

/// A response that checks that a single parse (e.g. when preparing a statement)
/// didn't produce an error
class check_parse
{
public:
    /// TODO: document
    check_parse() = default;

    /// TODO: document
    handler_setup_result setup(const request& req, std::size_t offset);

    /// TODO: document
    void on_message(const any_request_message& msg, std::size_t, extended_error& err)
    {
        detail::maybe_store_error(msg, err);
    }
};

/// A response that checks that a single close didn't produce an error
class check_close
{
public:
    /// TODO: document
    check_close() = default;

    /// TODO: document
    handler_setup_result setup(const request& req, std::size_t offset);

    /// TODO: document
    void on_message(const any_request_message& msg, std::size_t, extended_error& err)
    {
        detail::maybe_store_error(msg, err);
    }
};

}  // namespace nativepg

#endif
