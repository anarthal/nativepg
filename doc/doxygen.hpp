//
// Copyright (c) 2019-2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

// Template to use with Doxygen comments.

/**
 * @brief brief
 *
 * Details: rationale, effects...
 *
 * @par Preconditions
 * Only for functions, if they have a precondition (i.e. assert(xxx))
 *
 * @par Postconditions
 * Only for functions, and if it adds any relevant information.
 *
 * @par Await-postconditions
 * Only for functions returning an awaitable, and if it adds any relevant information.
 *
 * @par Exception safety
 * Only for functions.
 * One of:
 *   No-throw guarantee.
 *   Strong guarantee.
 *   Basic guarantee.
 * Include a:
 * @throws {exception} {condition}.
 *
 * @par Object lifetimes
 * For async stuff or if the function returns views
 *
 * @par Complexity
 * Include it only for functions in containers or where relevant.
 *      Linear in xxxx.
 *
 * @par Cancellation
 * Include only for Capy code returning an awaitable.
 * State whether cancellation is supported and with which guarantees.
 *
 * @par Handler signature
 * Only for Asio async functions.
 * The handler signature for this operation is `void(boost::system::error_code)`
 *
 * @par Per-operation cancellation
 * Only for Asio async functions.
 * This operation supports per-operation cancellation. <Describe effects>
 * The following `asio::cancellation_type_t` values are supported:
 *
 *   - `asio::cancellation_type_t::terminal`
 *   - `asio::cancellation_type_t::partial`
 *   - `asio::cancellation_type_t::total`
 *
 * @par Thread safety
 * Specify this for classes, and only when it is not evident.
 * E.g. do not specify this for aggregates
 * Distinct objects: safe.
 * Shared objects: unsafe.
 *
 * @par Failure modes
 * Specify this for functions returning a std::error_code or
 * await-returning a std::error_code or capy::results.
 * List all errors specifically issued by the function. If other errors
 * might also happen (e.g. network), reference them vaguely.
 * @li @ref client_errc::X when condition Y
 *
 * @tparam Document all template parameters, except for concepts.
 * @returns Document all return types, except for equality/relational operators.
 * @param Document all function params, except for equality/relational operators.
 * @relates Should be included only for standalone functions that are strongly
 *          related to an entity. E.g. operator==
 *
 * Do not document template specializations.
 */
