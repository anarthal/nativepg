//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_TYPES_REGISTRY_HPP
#define NATIVEPG_TYPES_REGISTRY_HPP

#include <boost/describe/class.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace nativepg::registries {


struct type_info
{
    std::uint32_t type_oid;
    std::string schema_name;
    std::string type_name;
    char type_delimiter;
    short schema_path_seqno;
    std::optional<std::uint32_t> array_element_oid;
    char type;
};

BOOST_DESCRIBE_STRUCT(
    type_info,
    (),
    (type_oid, schema_name, type_name, type_delimiter, schema_path_seqno, array_element_oid, type)
);

class types_registry
{
    static const std::string_view main_sql;

    std::unique_ptr<std::vector<type_info>> table_;

public:
    // Static members
    inline static const std::string_view load_sql() { return main_sql; }


    // Constructors and assignment operators
    types_registry(const std::vector<type_info>& table) : table_(std::make_unique<std::vector<type_info>>(table)) {}
    types_registry(const types_registry&) = delete;
    types_registry(types_registry&&) = delete;
    types_registry& operator=(const types_registry&) = delete;
    types_registry& operator=(types_registry&&) = delete;
    ~types_registry() = default;


    // Range support, so instances can be iterated
    auto begin() const { return table_->begin(); }
    auto end() const { return table_->end(); }
    std::size_t size() const { return table_->size(); }
    bool empty() const { return table_->empty(); }


    const type_info& find_by_oid(std::uint32_t oid) const
    {
        auto it = std::ranges::find_if(*table_, [oid](const type_info& info) { return info.type_oid == oid; });
        return *it;
    }

    const type_info& find_by_type_name(const std::string_view& schema_name, const std::string_view& type_name) const
    {
        auto it = std::ranges::find_if(*table_, [&schema_name, &type_name](const type_info& info) {
            return info.schema_name == schema_name && info.type_name == type_name;
        });
        return *it;
    }

    const type_info& find_by_type_name(const std::string_view& type_name) const
    {
        auto it = std::ranges::find_if(*table_, [&type_name](const type_info& info) {
            return info.type_name == type_name;
        });
        return *it;
    }
};

}  // namespace nativepg::registries

#endif // NATIVEPG_TYPES_REGISTRY_HPP
