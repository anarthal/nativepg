//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_FIELD_DESCRIPTIONS_VIEW_HPP
#define NATIVEPG_FIELD_DESCRIPTIONS_VIEW_HPP

#include <span>

#include "nativepg/responses/detail/dynamic_utils.hpp"

namespace nativepg {

/// A random-access, span-like view over a range of field descriptions.
/// Elements are materialized on access.
class field_descriptions_view
{
    std::span<const detail::offsetted_field_description> descrs_;
    const unsigned char* data_{};

public:
    /// TODO: document
    class iterator
    {
        const detail::offsetted_field_description* it_{};
        const unsigned char* data_{};

        friend class field_descriptions_view;
        iterator(const detail::offsetted_field_description* it, const unsigned char* data) noexcept
            : it_(it), data_(data)
        {
        }

    public:
        /// TODO: document
        using value_type = protocol::field_description;
        /// TODO: document
        using reference = protocol::field_description;  // prvalue, materialized on deref
        /// TODO: document
        using pointer = protocol::field_description;
        /// TODO: document
        using difference_type = std::ptrdiff_t;
        /// TODO: document
        using iterator_category = std::random_access_iterator_tag;

        /// TODO: document
        iterator() = default;

        /// TODO: document
        reference operator*() const { return it_->to_field_description(data_); }
        /// TODO: document
        reference operator[](difference_type n) const { return it_[n].to_field_description(data_); }

        /// TODO: document
        iterator& operator++() noexcept
        {
            ++it_;
            return *this;
        }
        /// TODO: document
        iterator operator++(int) noexcept
        {
            auto copy = *this;
            ++it_;
            return copy;
        }
        /// TODO: document
        iterator& operator--() noexcept
        {
            --it_;
            return *this;
        }
        /// TODO: document
        iterator operator--(int) noexcept
        {
            auto copy = *this;
            --it_;
            return copy;
        }
        /// TODO: document
        iterator& operator+=(difference_type n) noexcept
        {
            it_ += n;
            return *this;
        }
        /// TODO: document
        iterator& operator-=(difference_type n) noexcept
        {
            it_ -= n;
            return *this;
        }

        /// TODO: document
        friend iterator operator+(iterator it, difference_type n) noexcept { return it += n; }
        /// TODO: document
        friend iterator operator+(difference_type n, iterator it) noexcept { return it += n; }
        /// TODO: document
        friend iterator operator-(iterator it, difference_type n) noexcept { return it -= n; }
        /// TODO: document
        friend difference_type operator-(iterator lhs, iterator rhs) noexcept { return lhs.it_ - rhs.it_; }

        /// TODO: document
        friend bool operator==(iterator lhs, iterator rhs) noexcept { return lhs.it_ == rhs.it_; }
        /// TODO: document
        friend std::strong_ordering operator<=>(iterator lhs, iterator rhs) noexcept
        {
            return lhs.it_ <=> rhs.it_;
        }
    };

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
    using const_iterator = iterator;

    /// TODO: document
    field_descriptions_view() = default;
    /// TODO: document
    field_descriptions_view(
        std::span<const detail::offsetted_field_description> descr,
        const unsigned char* data
    ) noexcept
        : descrs_(descr), data_(data)
    {
    }

    /// Iterators
    iterator begin() const noexcept { return {descrs_.data(), data_}; }
    /// Iterators
    iterator end() const noexcept { return {descrs_.data() + descrs_.size(), data_}; }

    /// Capacity
    size_type size() const noexcept { return descrs_.size(); }
    /// Capacity
    bool empty() const noexcept { return descrs_.empty(); }

    /// Element access (all materialize a field_description by value)
    reference operator[](size_type i) const { return descrs_[i].to_field_description(data_); }
    // TODO: at()

    /// TODO: document
    reference front() const { return descrs_.front().to_field_description(data_); }
    /// TODO: document
    reference back() const { return descrs_.back().to_field_description(data_); }
};

}  // namespace nativepg

#endif
