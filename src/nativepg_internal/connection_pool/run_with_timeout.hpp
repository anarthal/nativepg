//
// Copyright (c) 2019-2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_RUN_WITH_TIMEOUT_HPP
#define NATIVEPG_RUN_WITH_TIMEOUT_HPP

#include <boost/capy/error.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>
#include <boost/capy/when_any.hpp>

#include <chrono>
#include <system_error>

#include "nativepg/io_backend.hpp"

namespace nativepg::detail {

// Runs aw with the specified timeout, or without any timeout at all if dur == 0
template <class Awaitable>
boost::capy::task<boost::capy::results<>> run_with_timeout(
    const bound_io_backend& back,
    Awaitable aw,
    std::chrono::steady_clock::duration dur
)
{
    // Most of the time, we do have a timeout, so we optimize for this case.
    // Doing this instead of a conditional is one less frame
    auto deadline = dur.count() > 0 ? std::chrono::steady_clock::now() + dur
                                    : (std::chrono::steady_clock::time_point::max)();

    // TODO: this is not good. Ideally, corosio::timeout()
    // would allow us to configure the awaitable that indicates timeout.
    auto algo = co_await boost::capy::when_any(
        [aw = std::move(aw)]() mutable -> boost::capy::task<boost::capy::results<std::error_code>> {
            co_return {std::error_code(), std::get<0>(co_await std::move(aw))};
        }(),
        back.delay(deadline)
    );
    if (algo.index() == 0u)
        co_return {std::get<0>(algo)};
    else if (algo.index() == 1u)
        co_return {std::get<1>(algo)};
    else
        co_return {boost::capy::error::timeout};
}

}  // namespace nativepg::detail

#endif
