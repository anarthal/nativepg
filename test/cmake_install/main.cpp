//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

// Smoke test for the installed package: creates a connection and exits.
// No server is required.

#include <boost/corosio/io_context.hpp>

#include "nativepg/connection.hpp"

namespace corosio = boost::corosio;

int main()
{
    corosio::io_context ctx;
    nativepg::connection conn{ctx.get_executor()};
    return conn.is_connected() ? 1 : 0;
}
