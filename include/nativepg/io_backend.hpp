//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_IO_BACKEND_HPP
#define NATIVEPG_IO_BACKEND_HPP

#include <boost/capy/concept/read_stream.hpp>
#include <boost/capy/concept/write_stream.hpp>
#include <boost/capy/io/any_stream.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>

#include <chrono>
#include <concepts>
#include <string_view>
#include <type_traits>

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

// TODO: use a proper address type

// clang-format off
template <class T>
concept transport =
    boost::capy::ReadStream<T> &&
    boost::capy::WriteStream<T> &&
    requires(T& transp, std::string_view host, unsigned short port)
    {
        {
            transp.connect(host, port)
        } -> std::convertible_to<boost::capy::task<boost::capy::results<>>>;
        transp.close();
    };
// clang-format on

// TODO: implement this
class any_transport : public boost::capy::any_stream
{
public:
    any_transport();
    any_transport(any_transport&&);
    any_transport(const any_transport&) = delete;
    any_transport& operator=(const any_transport&) = delete;
    any_transport& operator=(any_transport&&);
    ~any_transport();

    template <transport T>
        requires(!std::same_as<std::remove_cvref_t<T>, any_transport>)
    any_transport(T&& obj);

    template <transport T>
    any_transport(T* obj);

    boost::capy::task<boost::capy::results<>> connect(std::string_view host, unsigned short port);
    void close();
};

template <class T>
concept io_backend = requires {
    typename T::context_arg;
    requires requires(T::context_arg arg) {
        { T::make_transport(arg) } -> std::convertible_to<any_transport>;
        // TODO: this is improvable. We should be able to return a type-erased awaitable, like any_stream does
        {
            T::delay(arg, std::chrono::steady_clock::time_point{})
        } -> std::convertible_to<boost::capy::task<boost::capy::results<>>>;
    };
};

// TODO: implement this
class bound_io_backend
{
public:
    bound_io_backend();
    bound_io_backend(bound_io_backend&&);
    bound_io_backend(const bound_io_backend&) = delete;
    bound_io_backend& operator=(const bound_io_backend&) = delete;
    bound_io_backend& operator=(bound_io_backend&&);
    ~bound_io_backend();

    template <io_backend T>
    bound_io_backend(T, T::context_arg arg);

    any_transport make_transport() const;
    boost::capy::task<boost::capy::results<>> delay(std::chrono::steady_clock::time_point deadline) const;
};

}  // namespace nativepg

#endif
