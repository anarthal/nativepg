//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_RESULTSETS_HPP
#define NATIVEPG_RESULTSETS_HPP

#include "nativepg/responses/resultset_view.hpp"

namespace nativepg {

namespace protocol {
struct data_row;
}

/// A sequence of resultsets. Can accommodate the response to any number of SQL commands
class resultsets
{
    std::vector<detail::offsetted_field_description> field_descr_;
    std::vector<detail::offset_and_length> values_;
    std::vector<detail::resultset_descriptor> resultsets_;
    std::vector<unsigned char> data_;

public:
    /// TODO: document
    resultsets() = default;

    /// Makes the object empty, allowing for memory re-use
    void clear()
    {
        field_descr_.clear();
        values_.clear();
        resultsets_.clear();
        data_.clear();
    }

    // TODO: move to cpp

    /// Part of the unstable API. Should only be used by
    /// response authors.
    void add_row_description(const protocol::row_description& row_descr);

    /// Part of the unstable API. Should only be used by
    /// response authors.
    void add_row(const protocol::data_row& row);

    /// TODO: document
    void finish_resultset(
        std::size_t num_rows,
        std::size_t num_cols,
        command_info&& info,
        extended_error&& err
    );

    /// TODO: document
    class iterator
    {
        const detail::resultset_descriptor* it_{};
        const detail::offsetted_field_description* descr_{};
        const detail::offset_and_length* values_{};
        const unsigned char* data_{};

        friend class resultsets;
        iterator(
            const detail::resultset_descriptor* it,
            const detail::offsetted_field_description* descr,
            const detail::offset_and_length* values,
            const unsigned char* data
        ) noexcept
            : it_(it), descr_(descr), values_(values), data_(data)
        {
        }

    public:
        /// TODO: document
        using value_type = resultset_view;
        /// TODO: document
        using reference = resultset_view;  // prvalue, materialized on deref
        /// TODO: document
        using pointer = resultset_view;
        /// TODO: document
        using difference_type = std::ptrdiff_t;
        /// TODO: document
        using iterator_category = std::random_access_iterator_tag;

        /// TODO: document
        iterator() = default;

        /// TODO: document
        reference operator*() const noexcept { return {descr_, values_, data_, it_}; }
        /// TODO: document
        reference operator[](difference_type n) const noexcept { return {descr_, values_, data_, it_ + n}; }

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
    using value_type = resultset_view;
    /// TODO: document
    using size_type = std::size_t;
    /// TODO: document
    using difference_type = std::ptrdiff_t;
    /// TODO: document
    using reference = resultset_view;
    /// TODO: document
    using const_reference = resultset_view;
    /// TODO: document
    using const_iterator = iterator;

    /// Iterators
    iterator begin() const noexcept
    {
        return {resultsets_.data(), field_descr_.data(), values_.data(), data_.data()};
    }
    /// Iterators
    iterator end() const noexcept
    {
        return {resultsets_.data() + resultsets_.size(), field_descr_.data(), values_.data(), data_.data()};
    }

    /// Capacity
    size_type size() const noexcept { return resultsets_.size(); }
    /// Capacity
    bool empty() const noexcept { return resultsets_.empty(); }

    /// Element access (all materialize a resultset_view by value)
    reference operator[](size_type i) const noexcept
    {
        return {field_descr_.data(), values_.data(), data_.data(), resultsets_.data() + i};
    }
    // TODO: at()

    /// TODO: document
    reference front() const noexcept { return (*this)[0]; }
    /// TODO: document
    reference back() const noexcept { return (*this)[size() - 1u]; }
};

}  // namespace nativepg

#endif
