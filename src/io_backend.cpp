//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/capy/io/any_stream.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>

#include <string_view>
#include <utility>

#include "nativepg/io_backend.hpp"

namespace capy = boost::capy;

namespace nativepg {

any_transport::any_transport() = default;

any_transport::any_transport(any_transport&& rhs) noexcept
    : capy::any_stream(std::move(static_cast<capy::any_stream&>(rhs))),
      obj_(std::exchange(rhs.obj_, nullptr)),
      vt_(std::exchange(rhs.vt_, nullptr)),
      deleter_(std::exchange(rhs.deleter_, nullptr))
{
}

any_transport& any_transport::operator=(any_transport&& rhs) noexcept
{
    if (this != &rhs)
    {
        // This ends any operation in flight on our side, so it's safe
        // to destroy the object we were wrapping afterwards
        static_cast<capy::any_stream&>(*this) = std::move(static_cast<capy::any_stream&>(rhs));
        destroy_obj();
        obj_ = std::exchange(rhs.obj_, nullptr);
        vt_ = std::exchange(rhs.vt_, nullptr);
        deleter_ = std::exchange(rhs.deleter_, nullptr);
    }
    return *this;
}

any_transport::~any_transport()
{
    release_base();
    destroy_obj();
}

capy::task<capy::results<>> any_transport::connect(std::string_view host, unsigned short port)
{
    return vt_->connect(obj_, host, port);
}

void any_transport::close() { vt_->close(obj_); }

}  // namespace nativepg
