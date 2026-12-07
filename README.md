# nativepg: an async C++20 PostgreSQL client library based on Boost.Capy

- Asynchronous, based on C++20 coroutines.
- Based on Boost.Capy and Boost.Corosio (TODO: link).
- Native connector: fresh implementation of the protocol. Does not use `libq`.
- Focused on efficient patterns: easy pipelining, multiplexing, connection pools.
- Low-level primitives if you need them: low-level I/O functions, protocol library.

Note: need Asio support? Please comment on (TODO: link) this discussion.
We're trying to figure out if we need it or not.

This library aims to be the equivalent of Boost.MySQL for the PostgreSQL database.

## Installation

(TODO: claude please replicate what we do in CI here).

## Quick tutorial

Scope:

- Serialization functions to serialize and parse protocol messages.
- Sans-IO network algorithms, in the form of state machine classes, to implement the
  distinct protocol functionalities.
- Serialization functions to serialize and parse the distinct data types
  that can appear in a row.
- A connection class that uses the the points above to expose a simple Asio/Corosio interface for postgres
  (akin to `mysql::any_connection`).
- Functions to securely generate queries dynamically (akin to `mysql::format_sql`).
- A connection pool class (akin to `mysql::connection_pool`).

This is still a work in progress.

Any feedback is welcome. Please feel free to open an issue with your comments.
