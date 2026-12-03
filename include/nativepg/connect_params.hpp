//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_CONNECT_PARAMS_HPP
#define NATIVEPG_CONNECT_PARAMS_HPP

#include <string>

namespace nativepg {

/// TODO: document
struct connect_params
{
    // TODO: UNIX sockets
    // TODO: TLS

    /// TODO: document
    std::string hostname{"localhost"};

    /// TODO: document
    unsigned short port{5432};

    /// TODO: document
    std::string username{"postgres"};

    /// TODO: document
    std::string password{};

    /// TODO: document
    std::string database{"postgres"};

    // TODO: support arbitrary startup params?
};

}  // namespace nativepg

#endif
