//
// Copyright (c) 2019-2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_CO_CONNECTION_POOL_HPP
#define NATIVEPG_CO_CONNECTION_POOL_HPP

#include <boost/assert.hpp>
#include <boost/capy/concept/executor.hpp>
#include <boost/capy/ex/execution_context.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>

#include <chrono>
#include <cstddef>
#include <memory>
#include <utility>

#include "nativepg/co_connection.hpp"
#include "nativepg/connect_params.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/request.hpp"
#include "nativepg/responses/response_handler.hpp"

namespace nativepg {

namespace detail {
class dedicated_pool_node;
void return_connection(dedicated_pool_node&, bool should_reset);
co_connection& get_connection(dedicated_pool_node&);
class dedicated_pool;  // TODO: I don't like this
}  // namespace detail

/// Configuration for the dedicated connections of the pool.
/// I.e. the ones handed out by co_connection_pool::get_connection()
struct dedicated_pool_params
{
    /// The initial number of dedicated connections.
    /// When run() is called, this number of connections will be initially created.
    /// (Think of this as the minimum number of dedicated connections that a pool may have).
    /// Must be less than or equal to max_size.
    /// By default, connections are created on demand.
    std::size_t initial_size{0};

    /// The maximum number of dedicated connections. If a connection is requested, but none are
    /// available, a new connection will be established, up to this size.
    /// Multiplexed connections don't count towards this limit.
    /// You should choose this value according to your server's max_connections setting.
    /// The total number of connections that may be established to this server
    /// (including dedicated ones, multiplexed ones, and connections established by other applications)
    /// should be <= the configured limit. Defaults to 1/2 Postgre's default.
    /// If you are running several instances of your application against the same server,
    /// you should reduce this value.
    /// Must be greater than zero.
    std::size_t max_size{50};
};

/// Configuration for the multiplexed connections of the pool.
/// I.e. the ones used by co_connection_pool::exec()
struct multiplexed_pool_params
{
    /// Number of connections to create for multiplexing
    /// (i.e. for co_connection_pool::exec()).
    /// Must be greater than zero.
    std::size_t size{2u};
};

/// Configuration for the pool
struct pool_params
{
    /// How to reach the server
    connect_params transport;

    /// Configuration for the dedicated connections
    dedicated_pool_params dedicated{};

    /// Configuration for the multiplexed connections
    multiplexed_pool_params multiplexed{};

    /// Timeout for connection establishment (physical connect, TLS handshake, PostgreSQL session setup).
    /// Set it to zero to disable the timeout.
    std::chrono::steady_clock::duration connect_timeout{std::chrono::seconds(20)};

    /// Time that we wait after a connection establishment failure, before we try again.
    std::chrono::steady_clock::duration retry_interval{std::chrono::seconds(30)};

    /// Time interval that a connection must be idle (i.e. not given to the user)
    /// before a dummy request is sent.
    /// Set it to zero to disable pings.
    std::chrono::steady_clock::duration ping_interval{std::chrono::seconds(30)};

    /// Timeout for pings and resets.
    /// Set it to zero to disable the timeout.
    std::chrono::steady_clock::duration ping_timeout{std::chrono::seconds(10)};
};

/// Type returned by get_connection. Acts as a unique handle into a connection.
/// Once the handle is destroyed, the connection is returned to the pool.
class pooled_connection
{
    struct deleter
    {
        void operator()(detail::dedicated_pool_node* p) const { detail::return_connection(*p, true); }
    };

    std::unique_ptr<detail::dedicated_pool_node, deleter> node_;

    explicit pooled_connection(detail::dedicated_pool_node& node) noexcept : node_(&node) {}

    friend class detail::dedicated_pool;

public:
    /// Constructs an empty object, wrapping no connection
    pooled_connection() noexcept = default;

    /// Move operations have the usual move semantics for unique ownership types
    pooled_connection(pooled_connection&& other) = default;

    /// Move operations have the usual move semantics for unique ownership types
    pooled_connection& operator=(pooled_connection&& other) noexcept = default;

    /// The type is not copyable
    pooled_connection(const pooled_connection&) = delete;

    /// The type is not copyable
    pooled_connection& operator=(const pooled_connection&) = delete;

    /// Destroying a pooled connection returns it to the pool, if the object
    /// is valid
    ~pooled_connection() = default;

    /// Does the object point to a valid connection? Or is it 'empty'? I.e. default
    /// constructed, moved-from or already returned.
    bool valid() const noexcept { return node_ != nullptr; }

    /// Retrieves the underlying connection
    /// Precondition: `valid() == true`
    co_connection& get() noexcept { return detail::get_connection(*node_); }

    /// Retrieves the underlying connection
    /// Precondition: `valid() == true`
    const co_connection& get() const noexcept { return detail::get_connection(*node_); }

    /// TODO: document
    co_connection* operator->() noexcept { return &get(); }

    /// TODO: document
    const co_connection* operator->() const noexcept { return &get(); }

    /// Returns the connection to the pool, asking to skip reset.
    /// Precondition: `is_valid() == true`
    /// After this function returns, the object is invalid.
    void return_without_reset() noexcept
    {
        BOOST_ASSERT(valid());
        detail::return_connection(*node_.release(), false);
    }
};

/// A pool of connections. Pools offer two modes:
///  - Dedicated connections: use get_connection(). Use them when
///    you need exclusive access to a connection for a period of time.
///    E.g. for explicit transaction blocks, queries that change session state,
///    heavyweight queries, operations using exec_state, receive() or COPY.
///  - Multiplexed connections: use exec(). Use them for lightweight queries
///    that don't mutate session state. Several requests submitted through exec()
///    may be executed concurrently over the same connection.
///    E.g. for SELECT queries, or statements running in implicit transactions.
//
/// Running the pool: for the pool to work you must call run().
///   It establishes connections and keeps them healthy.
///   It must be called exactly once per pool.
//
/// Dedicated connections
/// =====================
//
/// Connection creation: performed by run(). At first,
///   pool_params::dedicated.initial_size connections are created.
///   When a connection is requested by get_connection(), and no
///   connection is available or in the process of being established,
///   run() creates a new connection.
///   This happens until pool_params::dedicated.max_size connections are created.
///   Further requests wait until a connection is returned to the pool.
///   Connections are created using the execution_context passed to the pool's constructor.
/// Connection retrieval: you get a connection calling get_connection.
///   If no connection is available (e.g. all of them are in use or the server is unhealthy),
///   blocks indefinitely. You may want to set a timeout on this function.
///   Once a healthy connection is retrieved, the pool won't execute any operations
///   on it until you return it to the pool.
/// Returning a connection to the pool: through pooled_connection's functions.
///   There are two modalities:
///     - With reset: asks the pool to perform cleanup on the connection before
///       handing it to other sessions. Safer but slower, because it requires
///       a round-trip to the server. Triggered by ~pooled_connection() and assigning to pooled_connection.
///     - Without reset: asks the pool to skip the reset step. Use it as an optimization,
///       when you know that you didn't mutate session state. E.g. if you ran a SELECT
///       that only returns data, this is safe. If you acquired an advisory lock, it is not.
///       Triggered by return_without_reset.
///       Use this semantic only when you're completely sure that your session didn't
///       leave anything behind. As a rule of thumb, if you encountered an error, don't
///       call return_without_reset.
///   All async operations on the underlying connection must complete before returning
///   the connection to the pool (i.e. `has_ops_in_flight() == false`). Otherwise, the
///   behavior is undefined.
/// Establishing a connection: performed in the background by run(), using co_connection::connect.
///   If session establishment fails or times out, pool_params::retry_interval is waited before
///   trying again. There is no retry limit.
/// Keeping a connection healthy: if a connection hasn't been handed to the user
///   for pool_params::ping_interval, a ping is issued. In the current implementation,
///   a ping consists of a Sync message, but this may change. The connection won't be handed
///   to the user while pinging. Pings don't run while the connection is in-use.
/// Resetting the connection: once a connection is returned, the pool tries to
///   clean up session state as much as possible. The pool may respond to you returning
///   a connection with the following actions (recall that these happen in the background, owned by run()):
///     - Nothing. If the pool evaluates that the connection is clean, it marks it as available immediately.
///       Cached notifications are discarded
///       (as per clear_cached_notifications() - this doesn't entail server round-trip).
///     - Session-reset. If the pool thinks that the connection works but its state has been modified,
///       it attempts to clean it up. This currently entails a `ROLLBACK` if a transaction block is open,
///       a `DISCARD ALL`, and a call to clear_cached_notifications().
///       This is lighter than re-establishing the connection, but requires a round-trip to the server.
///     - Re-establishing the connection. This is the most drastic (and heavyweight) action.
///   co_connection has some functions that indicate how clean a session is. The pool currently
///   looks for the following (although this may be expanded in the future):
///     - txn_status() is expected to be transaction_status::idle.
///     - is_connected() is expected to be true.
///     - has_leftovers() is expected to be false.
///   The decision is made as follows:
///     - If you used return_without_reset(), and the above indicators are clean, nothing is reset.
///     - If you didn't use return_without_reset(), and the above indicators are clean, a reset is issued.
///     - If the above indicators are not clean, either a reset or a re-establishment is performed,
///       regardless of what returning method you used. The exact logic is not specified.
/// Lifetime rules: the pool must outlive any pooled_connection retrieved by get_connection.
///   It is safe for run() to complete before all pooled_connection objects are destroyed.
//
/// Multiplexed connections
/// =======================
//
/// Connection creation: also performed by run(). Happens lazily,
///   when the first exec() is called, so if you never call exec(),
///   you don't pay for them. At that point, pool_params::multiplexed.size
///   connections are created. The pool doesn't add or remove connections
///   afterwards, although broken ones are re-established.
///   Connections are created using the execution_context passed to the pool's constructor.
///   Connections used for multiplexing are never used for dedicated purposes, and vice versa.
/// Establishing a connection: performed in the background by run(), using co_connection::connect.
///   If session establishment fails or times out, pool_params::retry_interval is waited before
///   trying again. There is no retry limit.
/// Keeping a connection healthy: TODO: implement this.
/// Using a connection with exec(): the pool routes the request to one of its multiplexed
///   connections, acting as a load balancer. co_connection::exec() is used to execute the request.
///   You don't get to choose which connection executes the request; if you need to, use a dedicated
///   connection.
/// Load balancing: the pool routes exec()'s to the connection that it considers least loaded.
///   In the current implementation, the (healthy) connection with the smallest number
///   of outstanding exec()'s is chosen. This assumes that all requests
///   take a similar amount of work. Future implementations might change the strategy.
/// Error handling: if the connection executing exec() encounters an error, it is
///   propagated. Requests are never retried, as they may have partially executed.
/// If all connections are unhealthy: exec() waits until one connection becomes healthy.
///   If the server never becomes available, exec() blocks indefinitely, so you may want
///   to set a timeout.
/// Calling exec() before run() waits until run() is called and a connection becomes
///   healthy, rather than failing. Calling exec() after run() completes fails with an
///   error that compares equal to capy::cond::canceled. exec()'s that are waiting for
///   a healthy connection when run() completes fail with that same error.
/// Lifetime rules: destroying a pool with outstanding exec() operations results in undefined behavior.
///   It is safe for run() to complete before all exec() operations complete.
class co_connection_pool
{
    struct impl;
    std::unique_ptr<impl> impl_;

    co_connection_pool(boost::capy::execution_context& ctx, pool_params&& params, int);

public:
    /// Throws if the params are invalid (e.g. negative timeouts).
    co_connection_pool(boost::capy::execution_context& ctx, pool_params params)
        : co_connection_pool(ctx, std::move(params), 0)
    {
    }

    /// TODO: document
    template <boost::capy::Executor Ex>
    co_connection_pool(const Ex& ex, pool_params params)
        : co_connection_pool(ex.context(), std::move(params), 0)
    {
    }

    /// TODO: document
    co_connection_pool(const co_connection_pool&) = delete;

    /// TODO: document
    co_connection_pool& operator=(const co_connection_pool&) = delete;

    /// TODO: document
    co_connection_pool(co_connection_pool&& other) = default;

    /// TODO: document
    co_connection_pool& operator=(co_connection_pool&& other) noexcept;

    /// TODO: document
    ~co_connection_pool();

    /// TODO: document
    bool valid() const noexcept { return impl_.get() != nullptr; }

    /// TODO: document
    boost::capy::task<boost::capy::results<>> run();

    /// TODO: document
    boost::capy::task<boost::capy::results<pooled_connection>> get_connection();

    /// TODO: document
    boost::capy::task<boost::capy::results<>> exec(
        const request& req,
        response_handler_ref handler,
        diagnostics* diag = nullptr
    );

    /// TODO: document
    template <response_handler ResponseHandler>
    boost::capy::task<boost::capy::results<>> exec(
        const request& req,
        ResponseHandler handler,
        diagnostics* diag = nullptr
    )
    {
        // Keep the handler alive
        co_return co_await exec(req, response_handler_ref(&handler), diag);
    }
};

}  // namespace nativepg

#endif
