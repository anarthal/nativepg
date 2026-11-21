//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_DETAIL_FIELD_TRAITS_NUMERIC_HPP
#define NATIVEPG_DETAIL_FIELD_TRAITS_NUMERIC_HPP

// This header is opt-in: it's included by nativepg/types/numeric.hpp, which is itself opt-in. Don't
// include it directly unless you also need nativepg/types/numeric.hpp's parsing functions.

#include <boost/assert.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>
#include <boost/multiprecision/number.hpp>

#include <cstdint>
#include <system_error>

#include "nativepg/extended_error.hpp"
#include "nativepg/field_traits.hpp"
#include "nativepg/field_view.hpp"
#include "nativepg/protocol/common.hpp"
#include "nativepg/types/numeric.hpp"

namespace nativepg::detail {

inline constexpr std::int32_t numeric_oid = 1700;

}  // namespace nativepg::detail

namespace nativepg {

// --- Parse
// There is no serialization counterpart: nativepg/types/numeric.hpp implements parsing only,
// so these types can't be used as query parameters yet.

// NUMERIC
template <unsigned Digits, class Exp, class Alloc, boost::multiprecision::expression_template_option ET>
struct parse_field_traits<
    boost::multiprecision::number<boost::multiprecision::cpp_dec_float<Digits, Exp, Alloc>, ET>>
{
    using value_type = boost::multiprecision::
        number<boost::multiprecision::cpp_dec_float<Digits, Exp, Alloc>, ET>;

    static std::error_code is_compatible(std::int32_t type_oid, [[maybe_unused]] const context& ctx)
    {
        return type_oid == detail::numeric_oid ? std::error_code{} : client_errc::incompatible_field_type;
    }

    static std::error_code parse(
        field_view from,
        [[maybe_unused]] std::int32_t type_oid,
        protocol::format_code code,
        value_type& to,
        [[maybe_unused]] const context& ctx
    )
    {
        if (from.is_null())
            return client_errc::unexpected_null;
        BOOST_ASSERT(type_oid == detail::numeric_oid);
        return code == protocol::format_code::binary ? types::parse_binary_numeric(from, to)
                                                     : types::parse_text_numeric(from, to);
    }
};

}  // namespace nativepg

#endif
