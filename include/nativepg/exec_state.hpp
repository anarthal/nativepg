//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_EXEC_STATE_HPP
#define NATIVEPG_EXEC_STATE_HPP

#include <boost/assert.hpp>

#include "nativepg/detail/exec_state_impl.hpp"
#include "nativepg/extended_error.hpp"

namespace nativepg {

namespace detail {
struct exec_state_access;
}

/// Tracks a single exec operation. Owns whatever the operation holds in the
/// connection, and releases it on destruction, so an abandoned operation
/// leaves the connection usable.
class exec_state
{
    detail::exec_state_impl impl_;

    friend struct detail::exec_state_access;

public:
    /// TODO: document
    exec_state() = default;

    /// TODO: document
    exec_state(const exec_state&) = delete;

    /// TODO: document
    exec_state(exec_state&&) = delete;

    /// TODO: document
    exec_state& operator=(const exec_state&) = delete;

    /// TODO: document
    exec_state& operator=(exec_state&&) = delete;

    /// TODO: document
    ~exec_state() { impl_.reset(); }

    /// Did the user call prepare_request()?
    bool is_prepared() const { return impl_.is_prepared(); }

    /// What should the writer side do next?
    write_status write_phase() const { return impl_.phase(); }

    /// Has the entire response been read?
    bool read_done() const { return impl_.read_done(); }

    /// Has the operation been abandoned? Abandonment happens when
    /// a connection is shutdown or becomes unhealthy after an exec_state
    /// has started one related operation, but hasn't completed yet.
    /// reset() or destroy the exec_state.
    bool is_abandoned() const { return impl_.abandoned; }

    /// Cannot be used while any associated read/write operations are in-progress.
    void reset() { impl_.reset(); }

    /// Returns the result produced by the response handler.
    /// Precondition: read_done().
    /// An error here is never fatal - other requests may still make progress.
    /// reset() invalidates the reference.
    const extended_error& handler_error() const
    {
        BOOST_ASSERT(read_done());
        return impl_.fsm->get_handler_error();
    }
};

namespace detail {

struct exec_state_access
{
    static exec_state_impl& get_impl(exec_state& st) { return st.impl_; }
};

}  // namespace detail

}  // namespace nativepg

#endif
