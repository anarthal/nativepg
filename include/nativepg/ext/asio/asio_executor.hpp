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

#include <boost/asio/execution/context.hpp>
#include <boost/asio/execution/executor.hpp>
#include <boost/asio/execution_context.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/query.hpp>
#include <boost/capy/ex/execution_context.hpp>

namespace nativepg {

// TODO: separate?
class context_service final : public boost::asio::execution_context::service,
                              public boost::capy::execution_context
{
    struct impl;
    impl* impl_;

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
        inner_.on_work_started();  // TODO: this won't work ifdef BOOST_ASIO_NO_TS_EXECUTORS
    }
    void on_work_finished() const noexcept { inner_.on_work_finished(); }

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
