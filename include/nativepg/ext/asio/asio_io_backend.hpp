//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_ASIO_IO_BACKEND_HPP
#define NATIVEPG_ASIO_IO_BACKEND_HPP

#include <boost/asio/any_io_executor.hpp>
#include <boost/asio/as_tuple.hpp>
#include <boost/asio/bind_cancellation_slot.hpp>
#include <boost/asio/cancellation_signal.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/capy/buffers.hpp>
#include <boost/capy/buffers/asio.hpp>
#include <boost/capy/ex/await_context.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>
#include <boost/system/error_code.hpp>

#include "nativepg/ext/asio/detail/use_capy.hpp"
#include "nativepg/io_backend.hpp"

namespace nativepg {

class asio_transport
{
    boost::asio::ip::tcp::socket sock_;
    boost::asio::ip::tcp::resolver resolv_;

public:
    explicit asio_transport(boost::asio::any_io_executor ex) : sock_(ex), resolv_(std::move(ex)) {}

    template <boost::capy::ConstBufferSequence Buffers>
    auto write_some(Buffers&& buffs)
    {
        return sock_.async_write_some(boost::capy::to_asio(std::forward<Buffers>(buffs)), detail::use_capy);
    }

    template <boost::capy::MutableBufferSequence Buffers>
    auto read_some(Buffers&& buffs)
    {
        return sock_.async_read_some(boost::capy::to_asio(std::forward<Buffers>(buffs)), detail::use_capy);
    }

    boost::capy::task<boost::capy::results<>> connect(std::string_view host, unsigned short port)
    {
        auto [ec, endpoints] = co_await resolv_.async_resolve(host, std::to_string(port), detail::use_capy);
        if (ec)
            co_return {ec};

        if (auto [ec2, ep] = co_await boost::asio::async_connect(sock_, endpoints, detail::use_capy); ec2)
            co_return {ec2};

        // Disable Nagle's algorithm.
        // Must be done after async_connect because it re-opens the socket
        // for every candidate endpoint, discarding options.
        sock_.set_option(boost::asio::ip::tcp::no_delay(true));

        co_return {};
    }

    void close()
    {
        // No tcp_socket::shutdown() here to match what libpq does.
        // At least on Linux, it does nothing:
        // both close() and shutdown(SHUT_RDWR) will send a RST if there is pending
        // data in the read buffer (e.g. a pending NotificationResponse),
        // and a FIN otherwise. Should't be a big deal.
        [[maybe_unused]] boost::system::error_code ec;
        ec = sock_.close(ec);
    }
};

struct asio_io_backend
{
    using context_arg = boost::asio::any_io_executor;

    static asio_transport make_transport(boost::asio::any_io_executor ex)
    {
        return asio_transport{std::move(ex)};
    }

    static boost::capy::task<boost::capy::results<>> delay(
        boost::asio::any_io_executor ex,
        std::chrono::steady_clock::time_point deadline
    )
    {
        // TODO: this is suboptimal
        boost::asio::steady_timer timer{std::move(ex)};
        timer.expires_at(deadline);
        co_return co_await timer.async_wait(detail::use_capy);
    }
};

// Factory function
inline bound_io_backend make_asio_backend(boost::asio::any_io_executor ex)
{
    return bound_io_backend{asio_io_backend(), std::move(ex)};
}

}  // namespace nativepg

#endif
