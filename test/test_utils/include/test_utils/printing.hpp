//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_TEST_PRINTING_HPP
#define NATIVEPG_TEST_PRINTING_HPP

#include <iosfwd>

namespace nativepg {

struct extended_error;
std::ostream& operator<<(std::ostream&, const extended_error&);

struct handler_setup_result;
std::ostream& operator<<(std::ostream& os, const handler_setup_result&);

struct command_info;
std::ostream& operator<<(std::ostream& os, const command_info&);

class diagnostics;
std::ostream& operator<<(std::ostream& os, const diagnostics&);

enum class encoding;
std::ostream& operator<<(std::ostream& os, encoding);

enum class write_status;
std::ostream& operator<<(std::ostream& os, write_status);

struct by_name_options;
std::ostream& operator<<(std::ostream& os, const by_name_options&);

namespace protocol {

struct notification_response;
std::ostream& operator<<(std::ostream& os, const notification_response&);

enum class transaction_status : unsigned char;
std::ostream& operator<<(std::ostream& os, transaction_status);

}  // namespace protocol

}  // namespace nativepg

#endif
