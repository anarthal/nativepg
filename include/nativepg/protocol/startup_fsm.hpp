//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_STARTUP_FSM_HPP
#define NATIVEPG_PROTOCOL_STARTUP_FSM_HPP

#include <boost/assert.hpp>
#include <system_error>

#include <cstddef>
#include <span>

#include "nativepg/connect_params.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/protocol/any_backend_message.hpp"
#include "nativepg/protocol/connection_state.hpp"
#include "nativepg/protocol/detail/scram_sha256_fsm.hpp"

namespace nativepg::protocol {

namespace detail {

class startup_fsm_impl
{
public:
    enum class result_type
    {
        done,
        read,
        write,
    };

    struct result
    {
        result_type type;
        std::error_code ec;

        result(std::error_code ec) noexcept : type(result_type::done), ec(ec) {}
        result(result_type t) noexcept : type(t) {}
    };

    explicit startup_fsm_impl(const connect_params& params) noexcept : params_(&params) {}

    result resume(connection_state& st, diagnostics& diag, const any_backend_message& msg = {});

    const connect_params& params() const { return *params_; }

private:
    int resume_point_{0};
    const connect_params* params_;
    scram_sha256_fsm scram_fsm_;
};

}  // namespace detail

/// TODO: document
class startup_fsm
{
public:
    /// TODO: document
    enum class result_type
    {
        /// TODO: document
        done,

        /// TODO: document
        read,

        /// TODO: document
        write,
    };

    /// TODO: document
    class result
    {
        result_type type_;
        union
        {
            std::error_code ec_;
            std::span<unsigned char> data_;
        };

        result(result_type t, std::span<unsigned char> data) noexcept : type_(t), data_(data) {}

    public:
        /// TODO: document
        result(std::error_code ec) noexcept : type_(result_type::done), ec_(ec) {}

        /// TODO: document
        static result read(std::span<unsigned char> buff) { return {result_type::read, buff}; }

        /// TODO: document
        static result write(std::span<const unsigned char> buff)
        {
            return {
                result_type::write,
                {const_cast<unsigned char*>(buff.data()), buff.size()}
            };
        }

        /// TODO: document
        result_type type() const { return type_; }

        /// TODO: document
        std::error_code error() const
        {
            BOOST_ASSERT(type_ == result_type::done);
            return ec_;
        }
        /// TODO: document
        std::span<const unsigned char> write_data() const
        {
            BOOST_ASSERT(type_ == result_type::write);
            return data_;
        }
        /// TODO: document
        std::span<unsigned char> read_buffer() const
        {
            BOOST_ASSERT(type_ == result_type::read);
            return data_;
        }
    };

    /// TODO: document
    explicit startup_fsm(const connect_params& params) noexcept : impl_(params) {}

    /// TODO: document
    result resume(
        connection_state& st,
        diagnostics& diag,
        std::error_code io_error,
        std::size_t bytes_read
    );

    /// TODO: document
    const connect_params& params() const { return impl_.params(); }

private:
    int resume_point_{0};
    detail::startup_fsm_impl impl_;
};

}  // namespace nativepg::protocol

#endif
