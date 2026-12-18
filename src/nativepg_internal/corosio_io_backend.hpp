//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_COROSIO_IO_BACKEND_HPP
#define NATIVEPG_COROSIO_IO_BACKEND_HPP

#include <boost/capy/ex/execution_context.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>
#include <boost/corosio/connect.hpp>
#include <boost/corosio/delay.hpp>
#include <boost/corosio/resolver.hpp>
#include <boost/corosio/socket_option.hpp>
#include <boost/corosio/tcp_socket.hpp>

#include <chrono>
#include <functional>
#include <string_view>

namespace nativepg::detail {

class corosio_transport
{
    boost::corosio::tcp_socket sock_;
    boost::corosio::resolver resolv_;

public:
    explicit corosio_transport(boost::capy::execution_context& ctx) : sock_(ctx), resolv_(ctx) {}

    template <boost::capy::ConstBufferSequence Buffers>
    auto write_some(Buffers&& buffs)
    {
        return sock_.write_some(std::forward<Buffers>(buffs));
    }

    template <boost::capy::MutableBufferSequence Buffers>
    auto read_some(Buffers&& buffs)
    {
        return sock_.read_some(std::forward<Buffers>(buffs));
    }

    boost::capy::task<boost::capy::results<>> connect(std::string_view host, unsigned short port)
    {
        auto [ec, endpoints] = co_await resolv_.resolve(host, std::to_string(port));
        if (ec)
            co_return {ec};

        if (auto [ec2, ep] = co_await boost::corosio::connect(sock_, endpoints); ec2)
            co_return {ec2};

        // Disable Nagle's algorithm.
        // Must be done after async_connect because it re-opens the socket
        // for every candidate endpoint, discarding options.
        if (auto ec = sock_.set_option(boost::corosio::socket_option::no_delay(true)))
        {
            // Something went very wrong. Close the socket so an error
            // here always means 'session not established'
            sock_.close();
            co_return {ec};
        }

        co_return {};
    }

    void close()
    {
        // No tcp_socket::shutdown() here to match what libpq does.
        // At least on Linux, it does nothing:
        // both close() and shutdown(SHUT_RDWR) will send a RST if there is pending
        // data in the read buffer (e.g. a pending NotificationResponse),
        // and a FIN otherwise. Should't be a big deal.
        sock_.close();
    }
};

struct corosio_io_backend
{
    using context_arg = std::reference_wrapper<boost::capy::execution_context>;

    static corosio_transport make_transport(std::reference_wrapper<boost::capy::execution_context> ctx)
    {
        return corosio_transport{ctx};
    }

    static boost::capy::task<boost::capy::results<>> delay(
        std::reference_wrapper<boost::capy::execution_context>,
        std::chrono::steady_clock::time_point deadline
    )
    {
        co_return co_await boost::corosio::delay(deadline);
    }
};

}  // namespace nativepg::detail

#endif
