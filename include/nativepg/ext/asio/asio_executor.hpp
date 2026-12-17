//
// Copyright (c) 2026 Vinnie Falco (vinnie.falco@gmail.com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// Official repository: https://github.com/cppalliance/capy
//

#ifndef NATIVEPG_ASIO_ASIO_EXECUTOR_HPP
#define NATIVEPG_ASIO_ASIO_EXECUTOR_HPP

#include <boost/asio/any_io_executor.hpp>
#include <boost/asio/execution/context.hpp>
#include <boost/asio/execution/executor.hpp>
#include <boost/asio/execution_context.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/is_executor.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/prefer.hpp>
#include <boost/asio/query.hpp>
#include <boost/capy/ex/execution_context.hpp>

#include <type_traits>

namespace nativepg {

// TODO: separate?
class context_service final : public boost::asio::execution_context::service,
                              public boost::capy::execution_context
{
public:
    static inline boost::asio::execution_context::id id{};

    explicit context_service(boost::asio::execution_context& ctx)
        : boost::asio::execution_context::service(ctx),
          boost::capy::execution_context(this)  // most-derived: target<T>() works
    {
    }

    void shutdown() override final
    {
        // TODO: will this cause trouble with abandonment?
        boost::capy::execution_context::shutdown();
    }

    ~context_service() = default;

    context_service(context_service const&) = delete;
    context_service& operator=(context_service const&) = delete;
};

template <class T>
concept asio_ts_executor = boost::asio::is_executor<T>::value;

// You might be wondering why is this required.
// Asio migrated away from the TS form of work tracking, which was simpler and non-RAII.
//   This is what Capy wants. The universal way of implementing work tracking in Asio is RAII-only
//   (either via prefer() or executor_work_guard). You can implement RAII over non-RAII, but not
//   vice-versa.
// io_context::executor_type and thread_pool::executor_type implement the TS interface,
//   but any_io_executor does not. And this is what Asio uses by default, so we should support it.
// We create a single of these RAII guard objects and keep a count to track work.
// When the work count goes down to zero, we destroy it. This is cheaper than
// creating a vector of guards.
template <boost::asio::execution::executor T>
class work_service : public boost::asio::execution_context::service
{
    static_assert(!asio_ts_executor<T>, "There are more efficient ways to do this for TS executors");

    // executor_work_guard is not movable (sigh)
    // TODO: I'm not very happy about storing a copy of the executor here and assume all executors
    //    of a certain type track work in the same way
    using tracked_type = std::decay_t<
        boost::asio::prefer_result_t<const T&, boost::asio::execution::outstanding_work_t::tracked_t>>;

    std::mutex mtx_;
    std::size_t count_{0u};
    bool shut_down_{false};
    std::optional<tracked_type> work_;  // engaged if count_ > 0; TODO: optional is really redundant
public:
    static inline boost::asio::execution_context::id id{};

    explicit work_service(boost::asio::execution_context& ctx) : boost::asio::execution_context::service(ctx)
    {
    }

    void work_started(const T& ex) noexcept
    {
        std::lock_guard<std::mutex> lk(mtx_);
        if (count_++ == 0 && !shut_down_)
            work_.emplace(boost::asio::prefer(ex, boost::asio::execution::outstanding_work.tracked));
    }

    void work_finished() noexcept
    {
        // Destroying the guard may invoke arbitrary code, so it shouldn't
        // be done with a mutex held.
        std::optional<tracked_type> released;
        {
            std::lock_guard<std::mutex> lk(mtx_);
            if (--count_ == 0)
                released.swap(work_);
        }
    }

    void shutdown() override final
    {
        // We want to destroy the guard during shutdown (not in the destructor).
        // The guard likely accesses other services (e.g. the scheduler), which might
        // be destroyed by that time.
        std::optional<tracked_type> released;
        {
            std::lock_guard<std::mutex> lk(mtx_);
            shut_down_ = true;
            released.swap(work_);
        }
    }

    ~work_service() = default;

    work_service(work_service const&) = delete;
    work_service& operator=(work_service const&) = delete;
};

template <class T>
concept has_running_in_this_thread = requires(const T& t) {
    { t.running_in_this_thread() } -> std::convertible_to<bool>;
};

template <boost::asio::execution::executor Ex>
class asio_executor
{
    Ex inner_;

    boost::asio::execution_context& get_asio_context() const
    {
        return boost::asio::query(inner_, boost::asio::execution::context);
    }

public:
    asio_executor(Ex ex) : inner_(std::move(ex))
    {
        boost::asio::use_service<context_service>(get_asio_context());
    }

    bool operator==(const asio_executor& other) const noexcept { return inner_ == other.inner_; }

    context_service& context() const noexcept
    {
        return boost::asio::use_service<context_service>(get_asio_context());
    }

    void on_work_started() const noexcept
    {
        if constexpr (asio_ts_executor<Ex>)
            inner_.on_work_started();
        else
            boost::asio::use_service<work_service<Ex>>(get_asio_context()).work_started(inner_);
    }

    void on_work_finished() const noexcept
    {
        if constexpr (asio_ts_executor<Ex>)
            inner_.on_work_finished();
        else
            boost::asio::use_service<work_service<Ex>>(get_asio_context()).work_finished();
    }

    std::coroutine_handle<> dispatch(boost::capy::coro_chain&& c) const
    {
        if constexpr (has_running_in_this_thread<Ex>)
        {
            if (inner_.running_in_this_thread())
                return c.release_handle();
        }

        post(std::move(c));
        return std::noop_coroutine();
    }

    void post(boost::capy::work_item&& c) const
    {
        try
        {
            boost::asio::post(inner_, std::move(c));
        }
        catch (...)
        {
            // A handler Asio took and then destroyed has given `c` up,
            // so the post must not also report it as still held.
            // TODO: looks sus
            if (c)
                throw;
        }
    }
};

}  // namespace nativepg

#endif
