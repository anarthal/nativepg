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
 * A type-erased transport, akin to `capy::any_stream`, plus connect and close functions.
 *
 * Like `any_stream`, this class supports two construction modes: owning (pass the
 * transport by value) and non-owning (pass a pointer to it, which must outlive
 * this object).
 *
 * TODO: can we state 'UB if destroyed with outstanding operations' and get rid of some bits?
 */
class any_transport : public boost::capy::any_stream
{
    using connect_fn =
        boost::capy::task<boost::capy::results<>> (*)(void* obj, std::string_view host, unsigned short port);
    using close_fn = void (*)(void* obj);
    using delete_fn = void (*)(void*);

    struct vtable
    {
        connect_fn connect;
        close_fn close;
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

    struct impl
    {
        void* obj{};  // The wrapped object. Owned by us if deleter_ != nullptr
        const vtable* vt{};
        delete_fn deleter{};
    } impl_{};

    // Ends any operation in flight and releases the resources held by
    // the base class. Must happen before destroying the wrapped object,
    // since operations in flight may reference it.
    void release_base() noexcept { static_cast<boost::capy::any_stream&>(*this) = boost::capy::any_stream{}; }

    void destroy_obj() noexcept
    {
        if (impl_.deleter != nullptr)
            impl_.deleter(impl_.obj);
    }

public:
    any_transport() = default;

    any_transport(any_transport&& rhs) noexcept
        : boost::capy::any_stream(std::move(static_cast<boost::capy::any_stream&>(rhs))),
          impl_(std::exchange(rhs.impl_, impl{}))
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
            impl_ = std::exchange(rhs.impl_, impl{});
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
        impl_ = {.obj = owner.release(), .vt = &vtable_for<type>::value, .deleter = +[](void* obj) noexcept {
                     delete static_cast<type*>(obj);
                 }};
    }

    /// Constructs a transport referencing `obj`, which must outlive `*this`.
    template <transport T>
    any_transport(T* obj) : boost::capy::any_stream{obj}, impl_{.obj = obj, .vt = &vtable_for<T>::value}
    {
    }

    /// True if `*this` wraps a transport.
    bool has_value() const noexcept { return impl_.obj != nullptr; }

    explicit operator bool() const noexcept { return has_value(); }

    boost::capy::task<boost::capy::results<>> connect(std::string_view host, unsigned short port)
    {
        return impl_.vt->connect(impl_.obj, host, port);
    }

    void close() { impl_.vt->close(impl_.obj); }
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

/**
 * A type-erased `io_backend`, bound to the context argument its operations require.
 *
 * The context argument is owned by `*this`. Note that it may be a reference
 * (e.g. `capy::execution_context&`), in which case the referenced object must
 * outlive `*this`.
 */
class bound_io_backend
{
    struct impl_base
    {
        virtual ~impl_base() {}
        virtual any_transport make_transport() = 0;
        virtual boost::capy::task<boost::capy::results<>> delay(
            std::chrono::steady_clock::time_point deadline
        ) = 0;
    };

    template <io_backend T>
    struct impl final : impl_base
    {
        T::context_arg arg_;

        // TODO: this is going to copy asio executors
        explicit impl(T::context_arg arg) : arg_(arg) {}

        any_transport make_transport() override final { return T::make_transport(arg_); }
        boost::capy::task<boost::capy::results<>> delay(
            std::chrono::steady_clock::time_point deadline
        ) override final
        {
            return T::delay(arg_, deadline);
        }
    };

    std::unique_ptr<impl_base> impl_;

public:
    bound_io_backend() = default;

    bound_io_backend(bound_io_backend&& rhs) noexcept = default;

    bound_io_backend(const bound_io_backend&) = delete;
    bound_io_backend& operator=(const bound_io_backend&) = delete;

    bound_io_backend& operator=(bound_io_backend&& rhs) noexcept = default;

    ~bound_io_backend() = default;

    /// Constructs a backend running on the context identified by `arg`.
    template <io_backend T>
    bound_io_backend(T, typename T::context_arg arg) : impl_(std::make_unique<impl<T>>(arg))
    {
    }

    /// True if `*this` holds a backend.
    bool has_value() const noexcept { return impl_ != nullptr; }

    explicit operator bool() const noexcept { return has_value(); }

    any_transport make_transport() const { return impl_->make_transport(); }

    boost::capy::task<boost::capy::results<>> delay(std::chrono::steady_clock::time_point deadline) const
    {
        return impl_->delay(deadline);
    }
};

}  // namespace nativepg

#endif
