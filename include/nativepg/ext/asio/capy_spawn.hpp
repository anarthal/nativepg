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
#include <boost/asio/default_completion_token.hpp>
#include <boost/asio/deferred.hpp>
#include <boost/asio/dispatch.hpp>
#include <boost/asio/execution/executor.hpp>
#include <boost/asio/executor_work_guard.hpp>
#include <boost/capy/concept/context_awaitable.hpp>
#include <boost/capy/concept/context_runnable.hpp>
#include <boost/capy/concept/execution_context.hpp>
#include <boost/capy/concept/executor.hpp>
#include <boost/capy/ex/frame_allocator.hpp>
#include <boost/capy/ex/run_async.hpp>

#include <exception>
#include <memory_resource>
#include <stop_token>
#include <type_traits>
#include <utility>

#include "nativepg/ext/asio/asio_executor.hpp"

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
        "capy_spawn: the task result type must not be std::exception_ptr"
    );

    static_assert(
        std::is_void_v<T> || std::is_default_constructible_v<T>,
        "capy_spawn: the task result type must be default constructible, "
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

        // The task frame was already allocated by `capy_spawn_wrapper`,
        // from the same resource that this `run_async` call installs:
        // the execution context's frame allocator. The two-call form of
        // `run_async` therefore brings nothing extra here; nested frames
        // come from the context's frame allocator either way.
        boost::capy::
            run_async(std::move(ex), std::move(st), capy_spawn_handler<Handler, result_type>(std::move(handler)))(
                std::move(task)
            );
    }
};

}  // namespace detail

/** Installs the frame allocator, then spawns the task when called once.

    This is the launcher returned by @ref capy_spawn. It holds the start
    state of the spawn: the capy executor and the Asio completion token.
    Its constructor installs the execution context's frame allocator as
    the thread-local frame allocator, so that the task, constructed as
    the argument of @ref operator(), allocates its coroutine frame from
    that resource. The destructor restores the previously installed
    allocator.

    The rvalue ref-qualifier on @ref operator() ensures the launcher can
    only be used as a temporary, which is what keeps the frame allocator
    installed for exactly the evaluation of the task argument.

    @warning **Always construct the task as the direct argument of the
    two-call expression `capy_spawn(ex)(task)`.** The same splits that
    defeat `run_async` defeat this launcher, silently and with no
    compile error: a task constructed in an earlier statement, a task
    forwarded through a helper function that performs the two-call
    pattern internally, or a `co_await` evaluated inside the task
    argument expression. In each case the coroutine frame is allocated
    before, or under a different, frame allocator. The spawn is still
    correct; the frame just does not come from the capy context.

    @par Thread Safety
    Distinct objects: Safe.
    Shared objects: Unsafe.

    @tparam Ex The capy executor type, satisfying @ref Executor.
    @tparam Token A Boost.Asio completion token.

    @see @ref capy_spawn, @ref run_async_wrapper
*/
template <boost::capy::Executor Ex>
class [[nodiscard]] capy_spawn_wrapper
{
    Ex ex_;
    std::pmr::memory_resource* saved_tls_;

public:
    /** Construct the launcher and install the frame allocator.

        Saves the current thread-local frame allocator, then installs the
        executor's execution context frame allocator in its place. The
        task, evaluated as the argument to @ref operator(), is therefore
        allocated from that resource.

        @param ex The capy executor the task will run on.
        @param token The Asio completion token to complete when the task
            finishes.
    */
    capy_spawn_wrapper(Ex ex) : ex_(std::move(ex)), saved_tls_(boost::capy::get_current_frame_allocator())
    {
        boost::capy::set_current_frame_allocator(ex_.context().get_frame_allocator());
    }

    /** Restore the previously installed frame allocator. */
    ~capy_spawn_wrapper() { boost::capy::set_current_frame_allocator(saved_tls_); }

    // Non-copyable, non-movable (must be used immediately)

    capy_spawn_wrapper(capy_spawn_wrapper const&) = delete;
    capy_spawn_wrapper(capy_spawn_wrapper&&) = delete;
    capy_spawn_wrapper& operator=(capy_spawn_wrapper const&) = delete;
    capy_spawn_wrapper& operator=(capy_spawn_wrapper&&) = delete;

    /** Spawn the task and initiate the Asio operation.

        The task runs on the capy executor bound at construction, and the
        completion token is completed with the task's result when the
        task finishes.

        @par Completion Signature

        The signature depends on the task's result type `T`:

        @li `void(std::exception_ptr)` when `T` is `void`,
        @li `void(std::exception_ptr, T)` otherwise.

        When the task exits with an unhandled exception, the handler
        receives that exception and a value-initialized `T`. A non-void
        `T` must therefore be default constructible.

        @tparam Task The task type, satisfying @ref ContextRunnable.

        @param task The task to run. It must not have been started, and
            it must be constructed as the direct argument of this call.

        @return Depends on the token, as usual for an Asio initiating
            function.
    */
    template <
        boost::capy::ContextRunnable Task,
        boost::asio::completion_token_for<detail::capy_spawn_signature_t<Task>> CompletionToken =
            boost::asio::deferred_t>
    auto operator()(Task task, CompletionToken&& token = {}) &&
    {
        return boost::asio::async_initiate<CompletionToken, detail::capy_spawn_signature_t<Task>>(
            detail::capy_spawn_initiate{},
            token,
            std::move(ex_),
            std::move(task)
        );
    }
};

/** Bind a capy executor to produce a launcher. Invoke the launcher with a task to spawn it.

    This is the bridge from Boost.Asio into capy: the task runs on the
    capy executor `ex`, and the Asio completion token is completed with
    the task's result when the task finishes.

    Construct the task as the direct argument of the two-call expression
    `capy_spawn(ex)(task)`; see @ref capy_spawn_wrapper.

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
    runs it inline, the handler may be invoked before the initiating
    expression returns.

    @par Allocation

    The launcher installs the execution context's frame allocator before
    the task argument is evaluated, so the task's own coroutine frame
    comes from that resource, as do the frames of everything it awaits.

    @par Example
    @code
    capy::task<int> compute();

    // With an explicit completion token:
    capy_spawn(ex, [](std::exception_ptr ep, int result)
    {
        if(! ep)
            std::cout << result << "\n";
    })(compute());

    // With the default token, inside an Asio coroutine:
    auto [ep, result] = co_await capy_spawn(ex)(compute());
    @endcode

    @par Thread Safety
    The launcher itself should only be used from one thread.

    @tparam Ex The capy executor type, satisfying @ref Executor.
    @tparam Token A Boost.Asio completion token for the signature above.

    @param ex The capy executor the task runs on.
    @param token The completion token. Defaults to the executor's
        default completion token, which is `asio::deferred`.

    @return A launcher that accepts the task.

    @see @ref capy_spawn_wrapper, @ref run_async, @ref ContextRunnable, @ref Executor
*/
template <boost::capy::Executor Ex>
[[nodiscard]] auto capy_spawn(Ex ex)
{
    return capy_spawn_wrapper<Ex>(std::move(ex));
}

/** Bind a context's executor to produce a launcher. Invoke the launcher with a task to spawn it.

    Equivalent to calling @ref capy_spawn with `ctx.get_executor()`.

    @tparam Ctx The execution context type, satisfying @ref ExecutionContext.
    @tparam Token A Boost.Asio completion token for the task's signature.

    @param ctx The execution context whose executor the task runs on.
    @param token The completion token. Defaults to the executor's
        default completion token, which is `asio::deferred`.

    @return A launcher that accepts the task.

    @see @ref capy_spawn
*/
template <boost::capy::ExecutionContext Ctx>
[[nodiscard]] auto capy_spawn(Ctx& ctx)
{
    return capy_spawn(ctx.get_executor());
}

template <boost::asio::execution::executor Ex>
    requires(!boost::capy::Executor<Ex>)
[[nodiscard]] auto capy_spawn(Ex ex)
{
    return capy_spawn_wrapper<asio_executor<Ex>>(std::move(ex));
}

// TODO: asio execution context overload?

}  // namespace nativepg

#endif
