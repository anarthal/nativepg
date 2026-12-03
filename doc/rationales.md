## Why `field_view::data_str()` if you have `field_view::data()`?

When values use the text format (a common choice), they really are strings of text.
Forcing a `reinterpret_cast` for this common use is not ergonomic.
`data_str()` is more explicit than `data()`. By writing it, the user is
acknowledging that their values are expected as text.

## Why not a single trait for serialization and deserialization?

Because some types make sense for serialization, but not for deserialization.
For example, `std::string_view` and `std::span` are suitable as parameters for
serialization because they are used once during the serialization process
and never used again. They are not suitable for deserialization, though:
the response to a command returning many rows may be split across multiple
network packets, and values from earlier packets would become invalid unless
they are copied into an owning type.

## Why can serialization fail?

There are rare cases where the C++ values can't be represented in the
protocol types, and the errors can't be detected at compile time.
For example, the protocol rejects values longer than `INT32_MAX` (2^31 - 1) bytes.
Such lengths are representable in C++, where `std::size_t` is unsigned.

## Why are types associated with a single OID during serialization, but with many during parsing?

PostgreSQL already performs a level of type coercion. Passing Postgres an `int4` where an `int8` is
required works. Accepting several C++ types for a single Postgres type when parsing
(e.g. `int4` being compatible with both `std::int32_t` and `std::int64_t`)
implements similar coercion rules on the C++ side.

## Why does `serializable_ref` deal with `format_code`, but not with the type's OID?

Because both parameter values and parameter format codes are part of the `bind`
message. The serialized parameter value should use the format code advertised
in `bind`. Making `serializable_ref` know about `format_code` makes it impossible
for them to go out of sync.

On the other hand, parameter type OIDs are specified in `parse` messages.
It is common to send `parse` independently of `bind` - this is the case when
preparing a statement and executing it later. For this reason,
it is not viable to embed the type's OID in `serializable_ref`.

## Why not split deserialization into two functions in the traits - one for text and another for binary?

Simplicity. When parsing, the protocol gives you:

- The type OID of what you are parsing - represented as an `std::int32_t`.
- The format code of what you are parsing - represented as a `format_code`.
- The raw bytes of the value, plus a flag indicating whether the value is `NULL` - represented as a `field_view`.

The current traits structure intends to stay as close to the protocol as possible.
It is true that this creates some duplication, especially regarding `NULL` checks.
We find this acceptable because writing traits is a specialized task - most users will never do it.
The alternative would be splitting types into nullable/non-nullable, with
different signatures. We think the complexity is not worth it.

A similar argument applies to serialization.

## Why does serialization represent NULL as a special error code?

This is the simplest and most robust alternative. Another option would be
changing `serializable_ref` to hold a special value when the contained value
is `NULL`. But this:

- Complicates `serializable_ref` - `function_ref` cannot represent an empty
  state, unlike `std::function`.
- Complicates serialization traits. A new function `bool is_null(const T& value)`
  would be required, with almost all types returning `false`.
- Makes the serialization function for nullable types less robust:

```cpp
// Serialization functions for std::optional<T>
static bool is_null(const std::optional<T>& value) { return !value.has_value(); }
static std::error_code serialize(const std::optional<T>& value, std::vector<unsigned char>& to) {
    // Trust that is_null was called correctly
    return field_serialize<T>(*value, to);
}
```

Recall that `std::error_code` values can represent conditions
that are not necessarily fatal errors - e.g. EOF.

## Why do handlers keep receiving messages after they report an error?

Handlers can report errors to make higher-level async operations fail.
For example, `into()` will make `exec()` fail if you passed a type
incompatible with what the database returned, or if the server returns an error.

These are usage errors, not protocol-level errors. After they happen,
the connection should still be usable. To achieve this, all the messages
related to the pipeline associated with the handler need to be read.

Why not just discard them? Handlers may be part of pipelines.
Some parts of the pipeline may be independent of the others.
A handler error in the first part shouldn't affect the rest of the pipeline.
For example:

```cpp
request req;
req.add_query("SELECT * FROM t1")
   .add_query("SELECT * FROM t2");
response res{into(vec1), into(vec2)};
```

The first query might fail, and the second one succeed.
For this to happen, `response` (which is a handler)
must keep receiving messages, even after reporting the first failure.

## Why don't `any_backend_message` and `any_request_message` use `std::variant`?

I don't like variants :) Now, on to the technical arguments:

- All alternatives in both types are trivially copyable and trivially
  destructible, so a `union`-based implementation is straightforward.
- A `std::variant` instantiation can't be forward-declared, but a custom class can.
- Variants with many alternatives (like `any_backend_message`) increase compile times.

The library is one of the biggest consumers of these types.
I initially coded this using `std::variant` and then switched to the custom class.
My code got simpler after the switch.

I've followed `boost::json::value` conventions for accessor names.

## Why do you disable Nagle's algorithm (TCP_NODELAY)?

In the past, I've had bad experiences with the interaction between Nagle's
algorithm and TCP delayed ACK (as explained
[here](https://brooker.co.za/blog/2024/05/09/nagle.html)) - see
[this issue in Boost.MySQL](https://github.com/boostorg/mysql/issues/181).

This library attempts to minimize latency. With Nagle enabled, in a pipelining
scenario where several concurrent requests are issued (e.g. concurrent
`co_connection::exec()` calls), only the first one will be sent to
the server. The rest may be held until the first one is acknowledged.

Note that both libpq and the Postgres server disable Nagle's algorithm
unconditionally, too.

## Why not a connection with managed reconnection, like in Boost.Redis?

Managed reconnection can be built on top of an unmanaged primitive, and the
reverse is not true.

Having control over reconnection is vital for `LISTEN`/`NOTIFY`
patterns. Postgres notifications have at-most-once delivery semantics,
meaning that a reconnection implies losing notifications.
For instance, when implementing a cache, a reconnection needs
to invalidate the cache.

Managed reconnection complicates connection pool implementations.
As [benchmarks](../bench/README.md#does-opening-more-than-one-multiplexed-connection-help-scale) show,
a single multiplexed connection doesn't scale well for Postgres - you need several. If you're dealing with a cluster,
some of these connections may be alive and some may not.
When the user submits a request, we need to assign it to a live connection,
which implies knowing the connection's state.

For us, the most valuable feature of Boost.Redis is automatic
request pipelining. I chose to support this as a built-in in
`co_connection::exec()`.

## Why does `exec()` support automatic pipelining? Why not an exclusive `exec()`?

[Benchmarks](../bench/README.md#are-multiplexed-connections-worth-it) show that pipelining
can improve performance a lot. Automatic pipelining in `exec()` has
[a cost](../bench/README.md#co_connectionexec-supports-multiplexing-how-much-overhead-does-this-add),
but it is small enough to not implement a dedicated function.

Having built-in pipelining in `exec()` also removes a pitfall for the user:
calling `exec()` twice in parallel now just works, and is faster than doing it
serially. I've seen many users shoot themselves in the foot with exclusive
semantics in Boost.MySQL.

## Why does `exec()` perform its own reads and writes, instead of a `run()` task?

It allows saner semantics in the presence of cancellation.
With this approach, when `exec()` is cancelled, its corresponding
read or write is cancelled too. Leftovers are cleaned up,
and `exec()` completes.

This simple scheme allows zero-copy implementations:
the request needs to be kept alive only until `exec()` completes.
If write operations are owned by `run()`, this is no longer true:
you need to either copy the request, or block cancellations in `exec()`
until the writer completes.

This design gives up the write coalescing that Boost.Redis does.
In Boost.Redis, pending writes are coalesced into a single, big
write, to save syscalls. [Benchmarks](../bench/README.md#is-write-coalescing-worth-it) don't
show much of a difference, attributing most of the performance gain
to pipelining rather than to coalescing.

## What happens if `exec()` is cancelled while a request is being executed?

Nothing. The connection is left usable, and other requests aren't affected.
`exec()` stores internally any leftovers, including partially-written
requests and partially-read responses. Subsequent `exec()`/`receive()` tasks
access this information and discard these leftovers before proceeding.

The bookkeeping information required to keep the connection running is minimal
because we require that all requests end in either a `Sync` or a `Query`.
This way, we can count `ReadyForQuery` messages to perform error recovery.

## Why is `receive()` a member of `co_connection` rather than a dedicated listener type?

A dedicated listener type was designed in some detail before being abandoned. It had
`add_channels()`/`remove_channels()` mutating a desired set, reconciled by the receive
loop, with `channel_subscribed`/`channel_error` events reporting progress.

There are problems with this:

1. Re-subscribing to channels is only one part of what needs to happen after a reconnection.
   Applications usually need to refresh stale data.
   Managed re-subscription makes more sense if you're also managing the entire
   reconnection process. But, as discussed
   [above](#why-not-a-connection-with-managed-reconnection-like-in-boostredis),
   we're trying to avoid these patterns.
2. Most patterns involving `LISTEN`/`NOTIFY` also require issuing arbitrary
   `exec()`s.
3. Error handling is problematic. There is no clean way to communicate to the user
   that subscribing to a channel failed. On the other hand, if `LISTEN` is issued
   with `exec()`, as a regular SQL command, error handling is no longer a problem.

To elaborate on the second point, there are two features of Postgres'
notification system that force listeners to issue `exec()`s:

1. Notifications have at-most-once delivery semantics.
   A disconnection means lost notifications. For example, when maintaining
   a cache, the client needs to query the rows of interest after
   issuing the `LISTEN` (recommended by [the Postgres docs](https://www.postgresql.org/docs/current/sql-listen.html)).
2. Notifications can have a payload, but it is small (8000 bytes max).
   When dealing with bigger sizes, you need to use notifications as signals
   to re-query the data of interest.

Back-pressure is also easier to implement, see
[the next section](#why-does-receive-drive-the-io-itself-instead-of-a-background-run-task-filling-a-queue).

In cluster deployments, allowing `exec()` on the same connection that calls `receive()`
also buys node affinity. Imagine that you are trying to maintain
an in-memory cache of some data (as in [this example](../example/listen_cache.cpp)).
A notification arrives, and you need to re-query some rows.
You could potentially use a separate connection (e.g. one from a connection pool)
to do this. But in a cluster setup, the pooled connection might target
a different node than the receiver. If that node hasn't received
the refreshed data yet, our query will return stale data.
This race condition is impossible when using `exec()` on the same connection
that got the notification.

## Why does `receive()` drive the I/O itself, instead of a background `run()` task filling a queue?

If `receive()` is implemented in terms of an internal queue, we've created
a producer/consumer pair (`run()` being the producer, and `receive()` the consumer).
To make this production-grade, we need to consider what happens when the
producer is faster than the consumer, and implement a back-pressure strategy.

This is a problem we face in Boost.Redis. We mitigate it by placing an upper bound
on the queue size, and stalling all connection reads when the queue fills.
This works but creates non-obvious traps: calling `exec()` and `receive()`
sequentially (a common pattern here) can deadlock, because the responses to `exec()`
may be queued after many notifications. I didn't want this limitation here.

When `receive()` is the one reading the socket, there is no queue and no explicit back-pressure policy.
If nobody calls either `receive()` or `exec()`, nobody reads, the kernel window closes, and the server
blocks. Back-pressure happens at the TCP level.

Notifications read by `exec()` are queued until someone reads
them with `receive()`. There is no upper limit to the queue size here.
This matches what `libpq` does.

This is not as bad as with a background `run()`, though,
because users can choose whether to call `exec()` or not.
Our recommendation is to create a dedicated connection for each listener
pattern that your application needs to implement. This connection
should use `exec()` only when needed by the listener pattern,
and not for unrelated queries. See the [cache example](../example/listen_cache.cpp).

## Why does `receive()` copy notifications to an output buffer, instead of returning a view?

Because notification payloads are always small (8000 bytes max).
Zero-copy strategies pay off when dealing with larger sizes.

Zero-copy would mean that `receive()` would return a view pointing
into the connection's read buffer. It would only remain valid until
the next `exec()` or `receive()` is called, since both need to read.
Additionally, notifications read by `exec()` need to be copied anyway.
I believe that zero-copy semantics for this use case would
be more trouble than they are worth.

`notification_vector` is a specialized container to make copying as cheap
as possible. It has a flat memory layout, and achieves amortized zero allocations
in steady state.

## Why does `receive()` return notifications in batch?

For efficiency. The server might send many notifications in a single
TCP segment, which can then be obtained in a single read syscall.
This is usually the case when a transaction generates several notifications.

Batching implies fewer coroutine suspensions, which usually helps performance.
It also encourages pipelining patterns in user code. For example, if a
notification batch reports 10 rows as updated, the user can compose a single
query to refresh them, rather than 10 individual queries.

## Why only allow a single `receive()` in-flight at a time?

For simplicity of the implementation. Allowing parallel `exec()`s buys performance,
but parallel `receive()`s don't, since `receive()` is batched.
Supporting several concurrent `receive()`s would add complexity without benefit.

## Why does `receive()` not report partial success?

I believe that partial success complicates user code,
and needs a strong justification to exist.

Partial success happens if `receive()`
reads some notifications successfully and then
encounters an error (e.g. network failure).
In this case, the notifications are handed to the user,
and the error is not reported. Because `receive()` is a member
of `co_connection`, it can mark the connection as failed.
`receive()` already fulfilled its contract of reading at least
one notification. Subsequent operations will encounter the
error.

## Why an exclusive mode for Copy-in and Copy-both?

While the connection is in Copy-in mode, only copy-related messages may be sent -
regular messages like `Query` or `Execute` are forbidden. If other requests were
issued in parallel, their messages could end up interleaved with the copy data.
Exclusive mode makes that impossible, by holding the write side for the entire operation.

Not requiring it would be equivalent to making it a precondition that the user has to
honor. That turns the failure into "sometimes an error", depending on whether other
requests happen to be in flight, which is hard to debug. Requiring exclusive mode makes
it always an error instead.

## Why does Copy-out not require exclusive mode?

Because Copy-out mode does not require the frontend to send any special messages to the
backend. Messages pipelined after a request that triggers Copy-out mode are queued until
Copy-out finishes. In this sense, Copy-out mode behaves like any other request.

## Why do I have to pass `exclusivity::exclusive` to `prepare_request`? Can't you deduce it?

No. There is no way to know whether a request will cause the connection to enter Copy-in
mode without running it. For example, a request with a `COPY myt FROM STDIN` won't
trigger Copy-in mode if `myt` does not exist.

## Why can't a request with an `Execute` yielding `CopyInResponse` contain more pipelined messages?

Such a request may only contain `Flush` and `Sync` messages after the `Execute`. Once the
backend enters Copy-in mode, any other message is forbidden, so the rest of a pipelined
request would reach a backend that can't accept it, and the server would issue an error
and close the connection. `Sync` is the exception, because the backend ignores it while in
Copy-in mode. We remember how many `Sync` messages were ignored and replay them after the
copy data is sent, to keep the connection in sync.

Since there is no way to tell from the request alone whether an `Execute` will trigger
Copy-in, we run this check as soon as the server reports Copy-in, and kill the connection
if you messed up.

## Why are reader and writer not fully independent for Copy-in operations?

For regular requests, reader and writer are fully independent: what you write doesn't
depend on what the server answers at all. Copy-in breaks this. Data should only be sent
once the server asks for it with a `CopyInResponse` - although this part is workable
around, since backends ignore `CopyData`, `CopyDone` and `CopyFail` received outside
Copy-in mode. The harder problem is `Sync`. Backends ignore `Sync` messages received while in Copy-in mode. To make things harder, under the extended protocol, the operation won't finish until we
write a `Sync` after the backend has left Copy-in mode. This happens only after we write
`CopyDone`/`CopyFail`, or the server sends an `ErrorResponse` (e.g. a bad row format).

As we know, there is no way to predict when a request will trigger
Copy-in mode except by running it. Also, a single `Query` message may trigger
Copy-in several times, since it can contain several statements separated by semicolons.

Making the writer independent would:

- Save one round-trip. This shouldn't be noticeable for
  the large transfers that justify using COPY in the first place (use `INSERT` otherwise).
- Make error detection worse: calling `write_some_copy_data` without ever
  issuing a COPY operation would succeed and do nothing, instead of being reported
  immediately.
- Make the implementation more complex, as the reader would need to know
  how many times `write_copy_done`/`write_copy_fail` were called to know how many
  `ReadyForQuery` messages to expect. This can lead to races because they can be called in parallel.
  The benefits don't outweigh the problems, so writing copy data waits until the server
  confirms that it wants data. `libpq` does the same.

## Why does writing copy data have `write_some` (rather than `write`) semantics?

Copy-in operations are usually high-volume and take a long time. Users might want to report
progress, set timeouts and retry failures. `write_some_copy_data` is a low-level primitive,
and higher-level primitives can be built on top of it. The opposite is not true.

## Why do `write_copy_done` and `write_copy_fail` require sending all the bytes passed to previous `write_some_copy_data` ops?

Although we expose a stream-like interface, the Copy-in protocol is not a stream: it uses a
sequence of length-prefixed messages. Once you start a message, you must send as many bytes as
you advertised, and you can't send another message until you finish the current one.
`CopyDone` and `CopyFail` are also messages, so they can't be sent until the last `CopyData`
has been fully written.

We could allow `write_copy_fail` with a half-written message by sending padding bytes to
finish the outstanding `CopyData`. However, this requires unbounded I/O, as the max
message size is `INT32_MAX`. The user can always abandon the `exec_state` and let the
connection die.

For this same reason, abandoning an `exec_state` while in Copy-in mode is
fatal, as opposed to abandoning any other request.

## What is `write_status::waiting_for_reader`?

It only happens for exclusive operations, and exists because of the coupling between reader
and writer in Copy-in mode. If the reader reports that Copy-in mode was entered, the writer
transitions to `write_status::copy_data`; otherwise, to `write_status::done`:

![write_status.svg](./write_status.svg)

## In `co_connection`, `copy_in()` takes a `BufferSource`, but `copy_out()` takes a `WriteSink`. Why the asymmetry?

There is a general asymmetry between read and write operations regarding who owns buffer space.
For write operations, the user owns the buffer (e.g. `request` owns a buffer, `write_some_copy_data`
operates on a user-supplied buffer). On the other hand, the connection owns the read buffer,
and read operations get views into it (e.g. all types passed to response handlers are views).

`copy_in()` and `copy_out()` try to minimize copying. Whoever owns the data passes views to the
consumer. With this in mind, we arrive at the design we have today:

- If `copy_in()` had taken a `ReadSource`, it would need to allocate internal buffer
  space, read from the source into this space, and then write the data to the server.
  In many cases, this forces a copy. A `BufferSource` moves the buffering responsibility to the user,
  potentially saving this copy.
- If `copy_out()` had taken a `BufferSink`, it would need to copy the received bytes
  into the buffer space provided by the sink. With the current architecture, this forces a copy.
  A `WriteSink` acknowledges that we own the read buffer and allows zero-copy.

_And why does the connection own the read buffer?_ Why not read `CopyData` messages
into the buffer space provided by a `BufferSink`?

This is viable, but it complicates the implementation a lot because:

- All messages sent by the server have headers containing their length and type.
  These are not part of the data stream and must be removed.
- A single read can (and usually does) read more than one message. Reading messages in batches
  is vital for performance because the server sends _many_ small messages
  (for `CopyData`, usually one per row).
- Asynchronous messages might be interleaved with `CopyData` messages.
  E.g. a `NotificationResponse` might arrive if we are subscribed to a channel.

## Why does `co_connection` attempt to detect fatal errors?

First, for security. Some fatal errors imply that the client and
server have become de-synchronized. If we received a message type
that is not legal in the current state, something has gone extremely wrong.
Maybe we had a bug in multiplexing. Insisting on using the connection opens
the door for exploits. Request B may end up receiving request A's response,
causing all sorts of bugs.

Second, to avoid deadlocks. In the case of a de-sync, `exec()` might be waiting
for a response that will never arrive, because it was incorrectly attributed.
If we detect such an error, we cancel `exec()`. In the context of a connection pool,
this allows returning the connection to the pool for cleanup.

Third, connection pools need to know if connections are healthy when
returned. Because they don't have access to what the user did with the connection,
having `is_connected()` tells them whether they should re-establish the connection or not.
`last_error()` aids with logging.

## Why `is_connected()` and not a status enum?

Early designs distinguished between `not_connected` and `fatal_error` statuses.
`fatal_error` is equivalent to `!is_connected() && !!last_error()`.
We preferred to avoid duplicate status info.

## Why does `exec_state` need an abandoned status?

Consider a query being executed using an `exec_state` and its associated functions.
The request has been written, but part of the response hasn't arrived yet.
At this point, a fatal error is encountered (or `shutdown()` is called).
The rest of the response is not going to arrive, even if the connection is re-established.

The user might inadvertently try to `read_some_response` again on the
`exec_state`. We need a way to tell them that the operation is dead
and not going to come back. It's not enough to cancel the current in-flight
operation. Any successive operations on this `exec_state` should also fail.
It's also not enough to check `co_connection::is_connected()`, because
connections might be re-established, while a half-executed `exec_state`
can't be recovered.

## Why are all network errors, except for cancellation, fatal?

At the moment, we operate on a defined subset of stream types.
For these, network errors other than cancellation are 'final',
meaning that further attempts to transfer bytes are not expected to make progress.

EOF is treated as a regular fatal error because a half-open
connection state, where we can write but not read, makes no sense.
After the read side is shut down, the connection is dead.

## For an established connection, `connect()` replaces the session instead of failing. Why?

It simplifies code dealing with reconnection. Consider a health check
implemented as a trivial query. If executing it fails, the server is probably gone.
But the server may also have answered with an error, leaving the session healthy.
Naive reconnection code reacts to both cases by calling `connect()` again.
If we made `connect()` fail for established sessions, that would be a bug.

Implementing these semantics requires no extra code, because `connect()` already
needs to deal with the leftovers that fatal errors may leave behind.
The error-if-connected semantics can be trivially implemented on top
of `connect()` and `is_connected()`, which is a good sign.

## Why does returning a connection to the pool require `!has_ops_in_flight()`?

The pool works with the following mental model:

- Before a connection is handed out by `get_connection()`, and after the connection
  is returned, it can only be touched by the pool. That is, only the pool can
  use its accessors and invoke its async operations.
- Once it's handed to the user, it can only be touched by the user.
  The pool must not access it in any way.

This model allows efficient use in multi-threaded situations, with a single
pool shared by many threads:

- The user is expected to create a strand protecting the pool. `run()` and `get_connection()`
  should be run within the pool's strand. Connection bookkeeping actions
  (the first bullet point in the list above) are performed by `run()` and `get_connection()`,
  and are protected by this strand.
- Once a connection has been obtained, the user can exit the pool's strand.
  This allows for true parallelism between independent sessions.
  If we think of strands as mutexes, the pool's mutex would be akin to a global lock.
  This design reduces the amount of code that runs under the global lock.
- Returning a connection to the pool can be run safely from any thread.

For this model to work, user sessions must not touch the connection in any way
after returning it. The pool can't wait for in-flight operations either,
because that would be a race condition. This leads to the precondition we're discussing.

## What's this `co_connection::reset_exec_states()`?

It exists for session cleanup within connection pools. Sessions might leave
`exec_state` objects representing requests mid-execution.
These need to be reset for the connection to be reusable.

`exec_state`'s destructor stores any leftovers in the connection object
to prevent de-syncs. This is dangerous within a connection pool. If we do
nothing, this would result in undefined behavior:

```cpp
exec_state st;
auto [ec, conn] = co_await pool.get_connection();
// Problematic: the connection is returned to the pool, and then exec_state's
// destructor modifies the connection to inform of potential leftovers.
// Violates the "user sessions don't touch the connection after returning it" principle
```

To make the above code well-defined, we call `co_connection::reset_exec_states()`
from the `pooled_connection` functions that return the connection to the pool.
This moves `exec_state` abandonment into the user's session.

Note: I don't like this. I think it's evidence that we allow too much
flexibility in `exec_state`. Other designs will be explored in the future.

## Why does `co_connection` have so many low-level primitives (like `clear_cached_notifications()`), instead of a `reset_session()` function?

I believe that `co_connection` should provide many low-level primitives
that can be composed to build useful things. Users should be able to write
connection pools themselves without relying on private APIs.

The pool resets sessions in the way I find safest and most useful, but this
is not the only possible choice. For instance, some users want prepared
statement caches. Future designs may allow the user to customize the reset logic.
When this happens, having individual pieces is more useful than a single function.

## Why does the pool reset unless `return_without_reset` is used? You have session status indicators, like `txn_status()`

For safety. Handing a user session a connection without the proper cleanup
is dangerous, and can lead to vulnerabilities.

The indicators we have don't cover all possible session state modifications.
See the [`DISCARD ALL` docs](https://www.postgresql.org/docs/current/sql-discard.html)
for the full list. As an example, if you acquire a lock
with `pg_advisory_lock`, the pool has no way to know you did.
Resetting here prevents a potential application-wide deadlock.

Ensuring cleanup is especially tricky in case of error.
If you're not sure what your session did, let the pool perform
a reset and cover you.

## Why does the pool need an `execution_context&` in the constructor? Why not make `run()` own the connections?

Connections might survive `run()`, so they can't be owned by it.
This is the case when `run()` is cancelled while a connection is still in use.
Connections must survive until the user returns them to the pool.

We could make `run()` wait unconditionally until the user returns
all connections, but it would make `run()` block for an arbitrary
amount of time, even in the presence of cancellations.
I've been trying to avoid this at all costs in the library,
as it's unintuitive and can lead to deadlocks.

## Why are row types opt-in? Why not support out-of-the-box reflection?

Support would need to be scoped to aggregates, which are the ones
normally used to represent plain data. An explicit opt-in
mechanism would still be needed for non-aggregates.

Even with this in place, it would create problems when supporting
libraries for pre-C++26 code. For example:

```cpp
struct my_row
{
  int field;
};
BOOST_DESCRIBE_STRUCT(my_row, (), (field))

auto h = into(vec); // do we use Describe or C++26 reflection?
```

This has the ability to create ODR violations. If one translation unit
sees the `BOOST_DESCRIBE_STRUCT` annotation if the other does not,
we have two conflicting definitions of what `into` means.

It would also create surprises for some types. Recall that
`std::array` is an aggregate, so this might compile and fail at runtime:

```cpp
std::vector<std::array<int, 10>> vec;
auto h = into(vec); // accepted, looks for a field named '_M_elems' in my machine
```

## Why having `row_traits`? Why not supporting just C++26 reflection annotations?

Annotations are very new, and we need to support pre-C++26 users.

Even where they are available, annotations are intrusive: you must own
the type to annotate it. A trait lets you adapt types you don't control.

Annotating also means including a `nativepg` header from the header that
declares your business types. Specializing a trait can be done elsewhere,
keeping your type definitions free of dependencies.

## Why having a single `row_traits` for each type? Why not a 'reflection policy' tag that gets passed to `into`?

It's simpler: there is a single answer to "how is this type mapped?".

It also opens the possibility to re-use `row_traits` for composite types.
Composites are regular types, and are parsed by the same machinery as
any other field, so a policy tag would need to be passed down
to the parse functions. With one mapping per type, we don't have this problem.
