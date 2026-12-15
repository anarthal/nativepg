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

#include <boost/asio/execution_context.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/post.hpp>
#include <boost/capy/ex/execution_context.hpp>

namespace nativepg {

// TODO: separate?
class context_service : public boost::asio::execution_context::service, public boost::capy::execution_context
{
    struct impl;
    impl* impl_;

public:
    static inline boost::asio::execution_context::id id{};

    // TODO: this needs to be generic
    explicit context_service(boost::asio::io_context& ioc)
        : boost::asio::execution_context::service(ioc),
          boost::capy::execution_context(this)  // most-derived: target<T>() works
    {
    }

    ~context_service();

    context_service(context_service const&) = delete;
    context_service& operator=(context_service const&) = delete;
};

class asio_executor
{
    boost::asio::io_context* ioc_;

public:
    asio_executor(boost::asio::io_context* ioc) : ioc_(ioc)
    {
        boost::asio::use_service<context_service>(*ioc_);
    }

    bool operator==(const asio_executor& other) const noexcept { return ioc_ == other.ioc_; }

    context_service& context() const noexcept { return boost::asio::use_service<context_service>(*ioc_); }

    void on_work_started() const noexcept
    {
        ioc_->get_executor().on_work_started();  // TODO: this won't work ifdef BOOST_ASIO_NO_TS_EXECUTORS
    }
    void on_work_finished() const noexcept { ioc_->get_executor().on_work_finished(); }

    std::coroutine_handle<> dispatch(boost::capy::coro_chain&& c) const
    {
        if (ioc_->get_executor().running_in_this_thread())
            return c.release_handle();
        else
        {
            post(std::move(c));
            return std::noop_coroutine();
        }
    }

    void post(boost::capy::work_item&& c) const
    {
        try
        {
            boost::asio::post(ioc_->get_executor(), std::move(c));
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
