//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_VIEWS_HPP
#define NATIVEPG_PROTOCOL_VIEWS_HPP

// Views that deserialize fields while iterating, avoiding copies.
// Not to be instantiated by the user with arbitrary types.
// Implemented in terms of internal traits that the library specializes for the types that might appear in
// messages. Avoids code duplication

#include <boost/assert.hpp>

#include <cstddef>
#include <iterator>
#include <span>

namespace nativepg {
namespace protocol {

namespace detail {

template <class T>
struct forward_traits;

template <class T>
struct random_access_traits;

void at_range_check(std::size_t i, std::size_t collection_size);

}  // namespace detail

/// View over a serialized collections of items of variable size
template <class T>
class forward_parsing_view
{
    std::size_t size_{};                     // number of items
    std::span<const unsigned char> data_;  // serialized items

public:
    /// TODO: document
    class iterator
    {
        const unsigned char* data_;  // pointer into the serialized collection

        iterator(const unsigned char* data) noexcept : data_(data) {}
        T dereference() const { return detail::forward_traits<T>::dereference(data_); }
        void advance() { data_ = detail::forward_traits<T>::advance(data_); }

        friend class forward_parsing_view;

    public:
        /// TODO: document
        using value_type = T;

        /// TODO: document
        using reference = T;

        /// TODO: document
        using pointer = T;

        /// TODO: document
        using difference_type = std::ptrdiff_t;

        /// TODO: document
        using iterator_category = std::forward_iterator_tag;

        /// TODO: document
        iterator& operator++() noexcept
        {
            advance();
            return *this;
        }
        /// TODO: document
        iterator operator++(int) noexcept
        {
            auto res = *this;
            advance();
            return res;
        }
        /// TODO: document
        reference operator*() const noexcept { return dereference(); }
        /// TODO: document
        bool operator==(iterator rhs) const noexcept { return data_ == rhs.data_; }
        /// TODO: document
        bool operator!=(iterator rhs) const noexcept { return !(*this == rhs); }
    };

    /// TODO: document
    using const_iterator = iterator;
    /// TODO: document
    using value_type = T;
    /// TODO: document
    using reference = value_type;
    /// TODO: document
    using const_reference = value_type;
    /// TODO: document
    using size_type = std::size_t;
    /// TODO: document
    using difference_type = std::ptrdiff_t;

    /// Constructs an empty view, with no items
    forward_parsing_view() = default;

    /// of the DataRow message, and must be valid. parse() performs this validation.
    /// Don't use this unless you know what you're doing (TODO: make this private?)
    forward_parsing_view(std::size_t size, std::span<const unsigned char> data) noexcept
        : size_(size), data_(data)
    {
    }

    /// The number of fields
    std::size_t size() const { return size_; }

    /// Is the range empty?
    bool empty() const { return size_ == 0u; }

    /// Range functions
    iterator begin() const { return iterator(data_.data()); }
    /// Range functions
    iterator end() const { return iterator(data_.data() + data_.size()); }
};

/// View over a collection of fixed-size items
template <class T>
class random_access_parsing_view
{
    const unsigned char* data_{};
    std::size_t size_{};  // number of items (as opposed to bytes)

    T unchecked_access(std::size_t i) const
    {
        return detail::random_access_traits<T>::dereference(data_ + sizeof(T) * i);
    }

public:
    /// TODO: document
    class iterator
    {
        const unsigned char* data_;  // pointer into the message

        iterator(const unsigned char* data) noexcept : data_(data) {}
        T dereference() const { return detail::random_access_traits<T>::dereference(data_); }
        void advance_by(std::ptrdiff_t i) { data_ += (sizeof(T) * i); }

        friend class random_access_parsing_view;

    public:
        /// TODO: document
        using value_type = T;

        /// TODO: document
        using reference = T;

        /// TODO: document
        using pointer = T;

        /// TODO: document
        using difference_type = std::ptrdiff_t;

        /// TODO: document
        using iterator_category = std::random_access_iterator_tag;

        /// TODO: document
        iterator& operator++() noexcept
        {
            advance_by(1);
            return *this;
        }
        /// TODO: document
        iterator operator++(int) noexcept
        {
            auto res = *this;
            advance_by(1);
            return res;
        }
        /// TODO: document
        iterator& operator--() noexcept
        {
            advance_by(-1);
            return *this;
        }
        /// TODO: document
        iterator operator--(int) noexcept
        {
            auto res = *this;
            advance_by(-1);
            return res;
        }
        /// TODO: document
        iterator& operator+=(std::ptrdiff_t n) noexcept
        {
            advance_by(n);
            return *this;
        }
        /// TODO: document
        iterator& operator-=(std::ptrdiff_t n) noexcept
        {
            advance_by(-n);
            return *this;
        }
        /// TODO: document
        iterator operator+(std::ptrdiff_t n) const noexcept
        {
            iterator res(*this);
            res.advance_by(n);
            return res;
        }
        /// TODO: document
        iterator operator-(std::ptrdiff_t n) const noexcept
        {
            iterator res(*this);
            res.advance_by(-n);
            return res;
        }
        /// TODO: document
        std::ptrdiff_t operator-(iterator rhs) const noexcept { return (data_ - rhs.data_) / sizeof(T); }
        /// TODO: document
        friend inline iterator operator+(std::ptrdiff_t n, iterator it) noexcept { return it + n; }

        /// TODO: document
        pointer operator->() const noexcept { return dereference(); }
        /// TODO: document
        reference operator*() const noexcept { return dereference(); }
        /// TODO: document
        reference operator[](std::ptrdiff_t i) const noexcept
        {
            iterator temp(*this);
            temp.advance_by(i);
            return temp.dereference();
        }

        /// TODO: document
        bool operator==(iterator rhs) const noexcept { return data_ == rhs.data_; }
        /// TODO: document
        bool operator!=(iterator rhs) const noexcept { return !(*this == rhs); }
        /// TODO: document
        bool operator<(iterator rhs) const noexcept { return data_ < rhs.data_; }
        /// TODO: document
        bool operator<=(iterator rhs) const noexcept { return data_ <= rhs.data_; }
        /// TODO: document
        bool operator>(iterator rhs) const noexcept { return data_ > rhs.data_; }
        /// TODO: document
        bool operator>=(iterator rhs) const noexcept { return data_ >= rhs.data_; }
        // TODO: spaceship?
    };

    /// TODO: document
    using const_iterator = iterator;
    /// TODO: document
    using value_type = T;
    /// TODO: document
    using reference = value_type;
    /// TODO: document
    using const_reference = value_type;
    /// TODO: document
    using size_type = std::size_t;
    /// TODO: document
    using difference_type = std::ptrdiff_t;

    /// Constructs an empty view, with no items
    random_access_parsing_view() = default;

    // TODO: make this uniform with the above

    /// size is the number of serialized items. data is a pointer to the storage
    /// where the items are serialized. Performs no validation.
    /// parse() performs this validation.
    /// Don't use this unless you know what you're doing (TODO: make this private?)
    random_access_parsing_view(const unsigned char* data, std::size_t size) noexcept
        : data_(data), size_(size)
    {
    }

    /// The number of integer values
    std::size_t size() const { return size_; }

    /// Is the range empty?
    bool empty() const { return size_ == 0u; }

    /// TODO: document
    T at(std::size_t i) const
    {
        detail::at_range_check(i, size_);
        return unchecked_access(i);
    }

    /// TODO: document
    T operator[](std::size_t i) const noexcept
    {
        BOOST_ASSERT(i < size());
        return unchecked_access(i);
    }

    /// TODO: document
    T front() const noexcept { return (*this)[0]; }

    /// TODO: document
    T back() const noexcept { return (*this)[size() - 1]; }

    /// Range functions
    iterator begin() const { return iterator(data_); }
    /// Range functions
    iterator end() const { return iterator(data_ + sizeof(T) * size_); }
};

}  // namespace protocol
}  // namespace nativepg

#endif
