//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_IO_BACKEND_HPP
#define NATIVEPG_IO_BACKEND_HPP

#include <boost/capy/io/any_stream.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>

#include <chrono>
#include <memory>
#include <string_view>

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

class transport
{
public:
    virtual ~transport() {}

    virtual boost::capy::any_stream as_stream() = 0;

    // TODO: use a proper address type
    virtual boost::capy::task<boost::capy::results<> > connect(
        std::string_view host,
        unsigned short port
    ) = 0;

    virtual void close() = 0;
};

class io_backend
{
public:
    virtual ~io_backend() {}

    virtual std::unique_ptr<transport> make_transport() = 0;

    // TODO: can we make this not a task? How does any_stream do it?
    // Also, the Asio backend will be creating timers like there was no tomorrow
    virtual boost::capy::task<boost::capy::results<> > delay(
        std::chrono::steady_clock::duration deadline
    ) = 0;
};

}  // namespace nativepg

#endif
