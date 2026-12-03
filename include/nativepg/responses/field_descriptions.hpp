//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_FIELD_DESCRIPTIONS_HPP
#define NATIVEPG_FIELD_DESCRIPTIONS_HPP

#include "nativepg/responses/field_descriptions_view.hpp"

namespace nativepg {

/// An owning, random-access range of field descriptions (one per column).
/// Elements are materialized on access.
class field_descriptions
{
    std::vector<detail::offsetted_field_description> field_descr_;
    std::vector<unsigned char> data_;

public:
    /// TODO: document
    using value_type = protocol::field_description;

    /// TODO: document
    using size_type = std::size_t;

    /// TODO: document
    using difference_type = std::ptrdiff_t;

    /// TODO: document
    using reference = protocol::field_description;

    /// TODO: document
    using const_reference = protocol::field_description;

    /// TODO: document
    using iterator = field_descriptions_view::iterator;  // TODO

    /// TODO: document
    using const_iterator = iterator;

    /// TODO: document
    field_descriptions() = default;

    /// The elements and their referenced data are owned by us, so the view's
    /// pointers stay valid after the temporary view is gone.
    field_descriptions_view as_view() const noexcept { return {field_descr_, data_.data()}; }

    /// TODO: document
    operator field_descriptions_view() const noexcept { return as_view(); }

    /// Removes all data, allowing for memory re-use
    void clear()
    {
        field_descr_.clear();
        data_.clear();
    }

    /// Part of the unstable API. Should only be used by
    /// response authors.
    void assign(const protocol::row_description& row_descr);

    /// Iterators
    iterator begin() const noexcept { return as_view().begin(); }

    /// Iterators
    iterator end() const noexcept { return as_view().end(); }

    /// Capacity
    size_type size() const noexcept { return field_descr_.size(); }

    /// Capacity
    bool empty() const noexcept { return field_descr_.empty(); }

    /// Element access (all materialize a field_description by value)
    reference operator[](size_type i) const { return as_view()[i]; }

    // TODO: at()

    /// Element access (all materialize a field_description by value)
    reference front() const { return as_view().front(); }

    /// Element access (all materialize a field_description by value)
    reference back() const { return as_view().back(); }
};

}  // namespace nativepg

#endif
