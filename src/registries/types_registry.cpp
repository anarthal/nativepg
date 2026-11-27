//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/multi_index/identity.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <boost/multi_index_container.hpp>

#include <algorithm>
#include <memory>
#include <new>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "nativepg/registries/types_registry.hpp"

using namespace boost::multi_index;

namespace nativepg::registries {

class types_registry::impl
{
public:
    static constexpr std::string_view main_sql = R"sql(
WITH path_order AS (
    -- Unnest the search path and assign sequence numbers
    SELECT
        schema_name,
        ordinality::int2 AS seqno
    FROM unnest(current_schemas(false)) WITH ORDINALITY AS t(schema_name, ordinality)
)
SELECT
    -- oid is unique in database
    t.oid AS type_oid,
    -- type name is unique in schema
    n.nspname AS schema_name,
    t.typname AS type_name,
    t.typdelim AS type_delimiter,
    -- Only return the search_path sequence number if the type is explicitly visible in the search_path
    p.seqno as schema_path_seqno,
    -- Is it an array? True if the type has an element type and typlen is variable (-1)
    CASE
        WHEN t.typlen = -1 and t.typelem !=0 THEN t.typelem
        ELSE NULL
    END AS array_element_oid,
    -- Is it an Enum type? ('e' stands for enum in typtype)
    -- Is it a Domain type? ('d' stands for domain in typtype)
    -- Is it a Composite type? ('c' stands for composite in typtype)
    -- Is it a Pseudo-type? ('p' stands for pseudo-type in typtype, like record, void)
    t.typtype as type
FROM pg_catalog.pg_type t
JOIN pg_catalog.pg_namespace n ON n.oid = t.typnamespace
-- Left join ensures we see ALL types, even if they aren't in the active search_path
LEFT JOIN path_order p ON p.schema_name = n.nspname
WHERE
    -- 0. We don't want the static oids
    t.oid >= 16400
AND
    pg_catalog.pg_type_is_visible(t.oid)
AND
    -- 1. Exclude composite types directly tied to real tables, views, or foreign tables
    (t.typrelid = 0 OR EXISTS (
        SELECT 1
        FROM pg_catalog.pg_class c
        WHERE c.oid = t.typrelid AND c.relkind = 'c' -- Keep only standalone composite types
    ))
    -- 2. Exclude the automatic array types generated for those table composite types
    AND NOT EXISTS (
        SELECT 1
        FROM pg_catalog.pg_type base
        JOIN pg_catalog.pg_class c ON c.oid = base.typrelid
        WHERE base.oid = t.typelem
          AND c.relkind != 'c'
    )
ORDER BY
    type_name,
    schema_path_seqno nulls last -- < Get first type in schema_path
;
    )sql";

    // std::unique_ptr<std::vector<type_info>> table_;
    //  define a multiply indexed set with indices by id and name
    typedef multi_index_container<
        type_info,
        indexed_by<
            // sort by type_info::type_oid
            ordered_unique<member<type_info, std::uint32_t, &type_info::type_oid> >,

            // sort by less<string> on name
            ordered_non_unique<member<type_info, std::string, &type_info::type_name> > > >
        table_type;
    using type_info_iterator = table_type::nth_index<1>::type::iterator;

    std::unique_ptr<table_type> table_;

    table_type::nth_index<0>::type& oid_index;
    table_type::nth_index<1>::type& name_index;

    impl(const std::vector<type_info>& types)
        : table_(std::make_unique<table_type>()), oid_index(table_->get<0>()), name_index(table_->get<1>())
    {
        table_->insert(types.begin(), types.end());
    }

    ~impl() = default;

    // Range support, so instances can be iterated
    [[nodiscard]] type_info_iterator begin() const { return name_index.begin(); }
    [[nodiscard]] type_info_iterator end() const { return name_index.end(); }
    [[nodiscard]] std::size_t size() const { return table_->size(); }
    [[nodiscard]] bool empty() const { return table_->empty(); }

    const std::tuple<std::error_code, const type_info&> find_by_oid(std::uint32_t oid) const
    {
        // get a view to index #1 (name)
        auto it = std::find_if(oid_index.begin(), oid_index.end(), [oid](const type_info& info) {
            return info.type_oid == oid;
        });
        std::error_code ec{};
        if (it == oid_index.end())
        {
            ec = std::make_error_code(std::errc::not_supported);
        }
        return {ec, *it};
    }

    const std::tuple<std::error_code, const type_info&> find_by_type_name(
        const std::string_view& type_name
    ) const
    {
        auto it = std::find_if(name_index.begin(), name_index.end(), [type_name](const type_info& info) {
            return info.type_name == type_name;
        });
        std::error_code ec{};
        if (it == name_index.end())
        {
            ec = std::make_error_code(std::errc::not_supported);
        }
        return {ec, *it};
    }

    void clear() { table_->clear(); }
};

class types_registry::type_info_iterator
{
    impl::type_info_iterator impl_it_;

public:
    explicit type_info_iterator(impl::type_info_iterator it) noexcept : impl_it_(it) {}

    void increment() noexcept { ++impl_it_; }
    const type_info& dereference() const noexcept { return *impl_it_; }
    bool equals(const type_info_iterator& other) const noexcept { return impl_it_ == other.impl_it_; }
};

types_registry::iterator::iterator(const type_info_iterator& it) noexcept
{
    static_assert(sizeof(type_info_iterator) <= storage_size);
    static_assert(alignof(type_info_iterator) <= alignof(void*));
    static_assert(std::is_trivially_copyable_v<type_info_iterator>);
    static_assert(std::is_trivially_destructible_v<type_info_iterator>);
    ::new (static_cast<void*>(storage_)) type_info_iterator(it);
}

types_registry::iterator& types_registry::iterator::operator++() noexcept
{
    std::launder(reinterpret_cast<type_info_iterator*>(storage_))->increment();
    return *this;
}

const type_info& types_registry::iterator::operator*() const noexcept
{
    return std::launder(reinterpret_cast<const type_info_iterator*>(storage_))->dereference();
}

bool types_registry::iterator::operator==(const iterator& other) const noexcept
{
    return std::launder(reinterpret_cast<const type_info_iterator*>(storage_))
        ->equals(*std::launder(reinterpret_cast<const type_info_iterator*>(other.storage_)));
}

bool types_registry::iterator::operator!=(const iterator& other) const noexcept { return !(*this == other); }

types_registry::types_registry(const std::vector<registries::type_info>& vec)
    : impl_(std::make_unique<impl>(vec))
{
}
types_registry::~types_registry() = default;

const std::string_view& types_registry::get_sql() { return impl::main_sql; }

// Range support, so instances can be iterated
types_registry::iterator types_registry::begin() const
{
    return types_registry::iterator(type_info_iterator(impl_->begin()));
}

types_registry::iterator types_registry::end() const
{
    return types_registry::iterator(type_info_iterator(impl_->end()));
}
std::size_t types_registry::size() const { return impl_->size(); }
bool types_registry::empty() const { return impl_->empty(); }

void types_registry::clear() { impl_->clear(); }

const std::tuple<std::error_code, const type_info&> types_registry::find_by_oid(std::uint32_t oid) const
{
    return impl_->find_by_oid(oid);
}
const std::tuple<std::error_code, const type_info&> types_registry::find_by_type_name(
    const std::string_view& type_name
) const
{
    return impl_->find_by_type_name(type_name);
}
}  // namespace nativepg::registries
