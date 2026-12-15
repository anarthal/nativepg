//
// Copyright (c) 2026 Vinnie Falco (vinnie.falco@gmail.com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// Official repository: https://github.com/cppalliance/capy
//

#ifndef NATIVEPG_ASIO_CAPY_SPAWN_HPP
#define NATIVEPG_ASIO_CAPY_SPAWN_HPP

#include <boost/asio/append.hpp>
#include <boost/asio/associated_cancellation_slot.hpp>
#include <boost/asio/associated_executor.hpp>
#include <boost/asio/async_result.hpp>
#include <boost/asio/cancellation_type.hpp>
#include <boost/asio/dispatch.hpp>
#include <boost/asio/executor_work_guard.hpp>
#include <boost/capy/concept/context_awaitable.hpp>
#include <boost/capy/concept/context_runnable.hpp>
#include <boost/capy/concept/execution_context.hpp>
#include <boost/capy/concept/executor.hpp>
#include <boost/capy/ex/run_async.hpp>

#include <exception>
#include <stop_token>
#include <type_traits>
#include <utility>

namespace nativepg {

namespace detail {

template <class T>
struct capy_spawn_signature
{
    using type = void(std::exception_ptr, T);
};

template <>
struct capy_spawn_signature<void>
{
    using type = void(std::exception_ptr);
};

// The Asio completion signature produced by spawning `Task`.
template <class Task>
using capy_spawn_signature_t = typename capy_spawn_signature<
    std::decay_t<boost::capy::awaitable_result_t<Task>>>::type;

/* The `run_async` completion handler that completes the Asio token.

   One object serves both the value and the exception path, so that
   the single Asio completion handler is owned in one place. It is
   passed to `run_async` as the result handler; `run_async` routes an
   unhandled exception to the same object because it is also invocable
   with `std::exception_ptr`.

   A work guard on the Asio handler's associated executor keeps that
   execution context alive until the spawned task completes. The capy
   side is kept alive by `run_async`, which holds the capy executor's
   work for the lifetime of the operation.
*/
template <class Handler, class T>
class capy_spawn_handler
{
    static_assert(
        !std::is_same_v<T, std::exception_ptr>,
        "asio_spawn: the task result type must not be std::exception_ptr"
    );

    static_assert(
        std::is_void_v<T> || std::is_default_constructible_v<T>,
        "asio_spawn: the task result type must be default constructible, "
        "because the completion signature carries a result alongside the "
        "exception_ptr"
    );

public:
    using executor_type = boost::asio::associated_executor_t<Handler>;

    explicit capy_spawn_handler(Handler h) : h_(std::move(h)), work_(boost::asio::get_associated_executor(h_))
    {
    }

    // `run_async` requires a nothrow move constructible handler. Asio's
    // binders (`bind_executor`, `bind_cancellation_slot`, ...) do not
    // declare their move constructors noexcept even when the move cannot
    // throw, so the guarantee is asserted here: a completion handler whose
    // move throws calls `std::terminate`.
    capy_spawn_handler(capy_spawn_handler&& other) noexcept
        : h_(std::move(other.h_)), work_(std::move(other.work_))
    {
    }

    // The task returned normally (void result).
    void operator()()
        requires std::is_void_v<T>
    {
        complete(std::exception_ptr());
    }

    // The task returned normally (non-void result).
    template <class U = T>
        requires(!std::is_void_v<U>)
    void operator()(U v)
    {
        complete(std::exception_ptr(), std::move(v));
    }

    // The task exited with an unhandled exception.
    void operator()(std::exception_ptr ep)
    {
        if constexpr (std::is_void_v<T>)
            complete(ep);
        else
            complete(ep, T());
    }

private:
    Handler h_;
    boost::asio::executor_work_guard<executor_type> work_;

    template <class... Args>
    void complete(std::exception_ptr ep, Args&&... args)
    {
        auto ex = work_.get_executor();
        boost::asio::dispatch(ex, boost::asio::append(std::move(h_), ep, std::forward<Args>(args)...));
        work_.reset();
    }
};

/* The initiation invoked by `asio::async_initiate`.
 */
struct capy_spawn_initiate
{
    template <class Handler, class Ex, class Task>
    void operator()(Handler handler, Ex ex, Task task) const
    {
        using result_type = std::decay_t<boost::capy::awaitable_result_t<Task>>;

        // Bridge Asio cancellation to a capy stop token. The slot owns a
        // copy of the stop source, so the stop state outlives this frame.
        std::stop_token st;
        auto slot = boost::asio::get_associated_cancellation_slot(handler);
        if (slot.is_connected())
        {
            std::stop_source ss;
            st = ss.get_token();
            slot.assign([ss = std::move(ss)](boost::asio::cancellation_type type) mutable {
                if ((type & boost::asio::cancellation_type::terminal) != boost::asio::cancellation_type::none)
                    ss.request_stop();
            });
        }

        // The task frame is already allocated, so the two-call form of
        // run_async brings no allocator benefit here; nested frames still
        // come from the context's frame allocator.
        boost::capy::
            run_async(std::move(ex), std::move(st), capy_spawn_handler<Handler, result_type>(std::move(handler)))(
                std::move(task)
            );
    }
};

}  // namespace detail

/** Start a task on a capy executor and complete an Asio completion token.

    This is the bridge from Boost.Asio into capy: the task runs on the
    capy executor `ex`, and the Asio completion token is completed with
    the task's result when the task finishes.

    @par Completion Signature

    The signature depends on the task's result type `T`:

    @li `void(std::exception_ptr)` when `T` is `void`,
    @li `void(std::exception_ptr, T)` otherwise.

    When the task exits with an unhandled exception, the handler
    receives that exception and a value-initialized `T`. A non-void `T`
    must therefore be default constructible.

    @par Cancellation

    If the token has an associated cancellation slot, a terminal
    cancellation request becomes a stop request on the stop token given
    to the task. The task observes it through the operations it awaits,
    or by reading @ref this_coro::stop_token. Partial and total
    cancellation are ignored.

    @par Completion Handler Invocation

    The handler is invoked through `asio::dispatch` on its associated
    executor, with a work guard held on that executor for the duration.
    A handler without an associated executor therefore runs inline, on
    the thread on which the task completed.

    If the task completes without ever suspending, and the capy executor
    runs it inline, the handler may be invoked before `asio_spawn`
    returns.

    @par Allocation

    Unlike the two-call form of @ref run_async, `asio_spawn` receives a
    task that is already constructed, so the task's own coroutine frame
    comes from the frame allocator installed where the task was created.
    The frames of everything the task awaits come from the execution
    context's frame allocator, as they do under @ref run_async.

    @par Example
    @code
    capy::task<int> compute();

    asio_spawn(ex, compute(),
        [](std::exception_ptr ep, int result)
        {
            if(! ep)
                std::cout << result << "\n";
        });
    @endcode

    @par Thread Safety
    Distinct objects: Safe.
    Shared objects: Unsafe.

    @tparam Ex The capy executor type, satisfying @ref Executor.
    @tparam Task The task type, satisfying @ref ContextRunnable.
    @tparam Token A Boost.Asio completion token for the signature above.

    @param ex The capy executor the task runs on.
    @param task The task to run. It must not have been started.
    @param token The completion token.

    @return Depends on `token`, as usual for an Asio initiating function.

    @see @ref run_async, @ref ContextRunnable, @ref Executor
*/
template <
    boost::capy::Executor Ex,
    boost::capy::ContextRunnable Task,
    BOOST_ASIO_COMPLETION_TOKEN_FOR(detail::capy_spawn_signature_t<Task>) Token>
auto capy_spawn(Ex ex, Task task, Token&& token)
{
    return boost::asio::async_initiate<Token, detail::capy_spawn_signature_t<Task>>(
        detail::capy_spawn_initiate{},
        token,
        std::move(ex),
        std::move(task)
    );
}

/** Start a task on a context's executor and complete an Asio completion token.

    Equivalent to calling @ref asio_spawn with `ctx.get_executor()`.

    @tparam Ctx The execution context type, satisfying @ref ExecutionContext.
    @tparam Task The task type, satisfying @ref ContextRunnable.
    @tparam Token A Boost.Asio completion token for the task's signature.

    @param ctx The execution context whose executor the task runs on.
    @param task The task to run. It must not have been started.
    @param token The completion token.

    @return Depends on `token`, as usual for an Asio initiating function.

    @see @ref asio_spawn
*/
template <
    boost::capy::ExecutionContext Ctx,
    boost::capy::ContextRunnable Task,
    BOOST_ASIO_COMPLETION_TOKEN_FOR(detail::capy_spawn_signature_t<Task>) Token>
auto capy_spawn(Ctx& ctx, Task task, Token&& token)
{
    return capy_spawn(ctx.get_executor(), std::move(task), std::forward<Token>(token));
}

}  // namespace nativepg

#endif
