//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_TYPES_REGISTRY_HPP
#define NATIVEPG_TYPES_REGISTRY_HPP

#include <boost/describe/class.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <vector>

namespace nativepg {

// Forward declarations
class co_connection;

namespace registries {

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
    // Forward declarations
    class impl;
    class type_info_iterator;

    class iterator
    {
    public:
        explicit iterator(const type_info_iterator& it) noexcept;
        iterator& operator++() noexcept;
        const type_info& operator*() const noexcept;
        bool operator==(const iterator& other) const noexcept;
        bool operator!=(const iterator& other) const noexcept;

    private:
        // Inline storage for the opaque type_info_iterator, so iterators never allocate.
        // Size and suitability are checked with static_asserts in the .cpp.
        static constexpr std::size_t storage_size = 4 * sizeof(void*);
        alignas(void*) unsigned char storage_[storage_size];
    };

    std::unique_ptr<impl> impl_;

public:
    // Constructors and assignment operators
    types_registry(const std::vector<registries::type_info>& vec);
    types_registry(const types_registry&) = delete;
    types_registry(types_registry&&) = delete;
    types_registry& operator=(const types_registry&) = delete;
    types_registry& operator=(types_registry&&) = delete;
    ~types_registry();

    static const std::string_view& get_sql();

    // Range support, so instances can be iterated
    [[nodiscard]] iterator begin() const;
    [[nodiscard]] iterator end() const;
    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] bool empty() const;

    void clear();

    const std::tuple<std::error_code, const type_info&> find_by_oid(std::uint32_t oid) const;
    const std::tuple<std::error_code, const type_info&> find_by_type_name(
        const std::string_view& type_name
    ) const;
};

}  // namespace registries
}  // namespace nativepg

#endif  // NATIVEPG_TYPES_REGISTRY_HPP
