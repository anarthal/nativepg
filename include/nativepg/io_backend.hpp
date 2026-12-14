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
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>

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

/**
 * A type-erased transport, following the same approach as `boost::capy::any_stream`.
 *
 * `read_some` and `write_some` are inherited from `boost::capy::any_stream`, which
 * dispatches them through its own vtables. `connect` and `close` are dispatched through
 * an additional vtable owned by this class.
 *
 * Like `any_stream`, this class supports two construction modes: owning (pass the
 * transport by value) and non-owning (pass a pointer to it, which must outlive
 * this object).
 */
class any_transport : public boost::capy::any_stream
{
    struct vtable
    {
        boost::capy::task<boost::capy::results<>> (*connect)(
            void* obj,
            std::string_view host,
            unsigned short port
        );
        void (*close)(void* obj);
    };

    template <transport T>
    struct vtable_for
    {
        static constexpr vtable value{
            +[](void* obj,
                std::string_view host,
                unsigned short port) -> boost::capy::task<boost::capy::results<>> {
                return static_cast<T*>(obj)->connect(host, port);
            },
            +[](void* obj) { static_cast<T*>(obj)->close(); },
        };
    };

    // The wrapped object. Owned by us iff deleter_ != nullptr
    void* obj_{};
    const vtable* vt_{};
    void (*deleter_)(void*) noexcept {};

    // Ends any operation in flight and releases the resources held by
    // the base class. Must happen before destroying the wrapped object,
    // since operations in flight may reference it.
    void release_base() noexcept { static_cast<boost::capy::any_stream&>(*this) = boost::capy::any_stream{}; }

    void destroy_obj() noexcept
    {
        if (deleter_ != nullptr)
            deleter_(obj_);
    }

public:
    any_transport() = default;

    any_transport(any_transport&& rhs) noexcept
        : boost::capy::any_stream(std::move(static_cast<boost::capy::any_stream&>(rhs))),
          obj_(std::exchange(rhs.obj_, nullptr)),
          vt_(std::exchange(rhs.vt_, nullptr)),
          deleter_(std::exchange(rhs.deleter_, nullptr))
    {
    }

    any_transport(const any_transport&) = delete;
    any_transport& operator=(const any_transport&) = delete;

    any_transport& operator=(any_transport&& rhs) noexcept
    {
        if (this != &rhs)
        {
            // This ends any operation in flight on our side, so it's safe
            // to destroy the object we were wrapping afterwards
            static_cast<boost::capy::any_stream&>(*this) = std::move(
                static_cast<boost::capy::any_stream&>(rhs)
            );
            destroy_obj();
            obj_ = std::exchange(rhs.obj_, nullptr);
            vt_ = std::exchange(rhs.vt_, nullptr);
            deleter_ = std::exchange(rhs.deleter_, nullptr);
        }
        return *this;
    }

    ~any_transport()
    {
        release_base();
        destroy_obj();
    }

    /// Constructs a transport taking ownership of `obj`.
    template <transport T>
        requires(!std::same_as<std::remove_cvref_t<T>, any_transport>)
    any_transport(T&& obj)
    {
        using type = std::remove_cvref_t<T>;
        auto owner = std::make_unique<type>(std::forward<T>(obj));
        static_cast<boost::capy::any_stream&>(*this) = boost::capy::any_stream(owner.get());
        obj_ = owner.release();
        vt_ = &vtable_for<type>::value;
        deleter_ = +[](void* obj) noexcept { delete static_cast<type*>(obj); };
    }

    /// Constructs a transport referencing `obj`, which must outlive `*this`.
    template <transport T>
    any_transport(T* obj) : boost::capy::any_stream(obj), obj_(obj), vt_(&vtable_for<T>::value)
    {
    }

    /// True if `*this` wraps a transport.
    bool has_value() const noexcept { return obj_ != nullptr; }

    explicit operator bool() const noexcept { return has_value(); }

    boost::capy::task<boost::capy::results<>> connect(std::string_view host, unsigned short port)
    {
        return vt_->connect(obj_, host, port);
    }

    void close() { vt_->close(obj_); }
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
