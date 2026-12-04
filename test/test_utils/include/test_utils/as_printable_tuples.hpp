//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_TEST_AS_PRINTABLE_TUPLES_HPP
#define NATIVEPG_TEST_AS_PRINTABLE_TUPLES_HPP

#include <boost/mp11/algorithm.hpp>

#include <iostream>
#include <ostream>
#include <ranges>
#include <tuple>

// std::tuple doesn't have operator<<

namespace nativepg::test {

namespace detail {

template <class... T>
void print_tuple(std::ostream& os, const std::tuple<T...>& t)
{
    constexpr std::size_t N = sizeof...(T);

    bool is_first = true;
    os << "{ ";
    boost::mp11::mp_for_each<boost::mp11::mp_iota_c<N>>([&](auto I) {
        os << (is_first ? "" : ", ") << std::get<I>(t);
        is_first = false;
    });
    os << " }";
}

}  // namespace detail

template <class... Ts>
struct tuple_wrapper
{
    std::tuple<Ts...> t;

    constexpr friend bool operator==(const tuple_wrapper&, const tuple_wrapper&) = default;
    friend std::ostream& operator<<(std::ostream& os, const tuple_wrapper& v)
    {
        detail::print_tuple(os, v.t);
        return os;
    }
};

inline constexpr auto as_printable_tuples = std::ranges::views::transform([](const auto& t) {
    return tuple_wrapper{t};
});

}  // namespace nativepg::test

#endif
