//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_MULTIPLEXER_HPP
#define NATIVEPG_MULTIPLEXER_HPP

#include <boost/capy/buffers.hpp>
#include <boost/capy/buffers/make_buffer.hpp>
#include <boost/capy/error.hpp>
#include <boost/capy/ex/async_event.hpp>
#include <boost/capy/ex/async_mutex.hpp>
#include <boost/capy/io/any_stream.hpp>
#include <boost/capy/io/write.hpp>
#include <boost/capy/results.hpp>
#include <boost/capy/task.hpp>
#include <boost/capy/when_all.hpp>
#include <boost/capy/when_any.hpp>
#include <boost/intrusive/list.hpp>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <span>
#include <utility>
#include <vector>

#include "nativepg/capy-stub/ex/async_condition.hpp"
#include "nativepg/capy-stub/ex/wait_until.hpp"
#include "nativepg/detail/exec_state_impl.hpp"
#include "nativepg/exclusivity.hpp"
#include "nativepg/notification_vector.hpp"
#include "nativepg/protocol/async.hpp"
#include "nativepg/request.hpp"
#include "nativepg/responses/any_request_message.hpp"

// TODO: impl notes
// TODO: encapsulation here is completely broken. This needs a refactor when we write its unit tests

namespace nativepg::detail {

class multiplexer
{
public:
    multiplexer() = default;

    void stop()
    {
        // Mark ourselves as stopped
        stopped_ = true;

        // Remove all pending tasks and mark them as dead
        active_tasks_.clear_and_dispose([](exec_state_impl* exec_st) {
            exec_st->abandoned = true;
            exec_st->evt.set();
        });

        // Wake the receiver, if any
        receive_cv_.notify_one();

        // If anyone was holding the write mutex, unlock it.
        // Because we're stopped, successive enter() attempts will fail.
        // TODO: I don't like this. Reading the impl this should work,
        //   but I don't think you're supposed to unlock from a coro != than the one that locked.
        if (write_mtx_.is_locked())
            write_mtx_.unlock();
    }

    void restart()
    {
        BOOST_ASSERT(active_tasks_.empty());
        BOOST_ASSERT(!write_mtx_.is_locked());
        trailing_rfqs_ = 0u;
        receiver_reading_ = false;
        stopped_ = false;

        // TODO: I hate this. This can't be cleared in stop() because
        // there might be a pending stream write pointing to these bytes
        pending_write_.clear();
    }

    bool is_write_locked() const { return write_mtx_.is_locked(); }

    // Gets a buffer containing leftover bytes from previous execs
    // that should be written before our request
    std::span<const unsigned char> previous_write_bytes() const { return pending_write_; }

    // Records bytes that reached the server. The leading bytes belong to leftovers
    // from previously abandoned requests, and the rest to st's own request.
    void on_bytes_written(exec_state_impl& st, std::size_t bytes_written)
    {
        if (st.abandoned)
            return;

        BOOST_ASSERT(st.writer_st == exec_state_impl::writer_status::locked);

        // Did we manage to write any leftover bytes from previous execs?
        if (!pending_write_.empty())
        {
            const std::size_t consumed_bytes = (std::min)(bytes_written, pending_write_.size());
            pending_write_.erase(pending_write_.begin(), pending_write_.begin() + consumed_bytes);
            bytes_written -= consumed_bytes;
        }

        // The rest belongs to our own request
        if (bytes_written > 0u)
        {
            // Part of the request has been sent to the server, at least
            st.bytes_written += bytes_written;
            BOOST_ASSERT(st.bytes_written <= st.get_request().payload().size());
        }
    }

    // Releases the write side. If the request wasn't written in full, whatever is
    // left is handed over to the next writer, so the connection doesn't desync.
    // TODO: this calls potentially-throwing functions and is called from a destructor.
    // An exception here leaves the connection in an unrecoverable state.
    // Exceptions here are rare, so we'll handle this later.
    void report_writer_exit(exec_state_impl& st)
    {
        if (st.abandoned)
            return;

        BOOST_ASSERT(st.writer_st == exec_state_impl::writer_status::locked);

        // Subsequent execs need to send whatever we didn't
        // if they want to keep the connection healthy
        auto payload = st.get_request().payload();
        if (st.request_committed() && st.bytes_written < payload.size())
            pending_write_.assign(payload.begin() + st.bytes_written, payload.end());

        // The writer is done
        st.writer_st = exec_state_impl::writer_status::done;

        // Unlock the mutex if required
        if (st.excl == exclusivity::shared)
        {
            BOOST_ASSERT(write_mtx_.is_locked());
            write_mtx_.unlock();
        }

        // Potentially unlock the following op
        if (st.read_done())
            on_both_exited(st);
    }

    // Reports that the reader has exited with a fatal failure
    void report_reader_exit(exec_state_impl& st)
    {
        if (st.abandoned)
            return;
        st.reader_done = true;
        if (st.payload_written())
            on_both_exited(st);
    }

    // Registers a task within the multiplexer and waits for the writer's turn.
    // The state and its request must be kept alive until the state is reset
    boost::capy::task<boost::capy::results<>> enter(exec_state_impl& exec_st)
    {
        BOOST_ASSERT(!exec_st.is_linked());

        // Wait for our turn to write. A stop here counts as a failure to acquire the mutex
        if (auto [ec] = co_await write_mtx_.lock(); ec)
            co_return {ec};
        if (stopped_)
        {
            write_mtx_.unlock();
            co_return {boost::capy::error::canceled};
        }

        // We now hold the write mutex and owe an exit report
        exec_st.writer_st = exec_state_impl::writer_status::locked;

        // Register what we are doing, so no other reader takes our turn
        exec_st.pending_rfqs = std::exchange(trailing_rfqs_, 0u);
        active_tasks_.push_back(exec_st);

        // If there is no-one reading, set the event so the reader doesn't deadlock
        if (&active_tasks_.front() == &exec_st && !receiver_reading_)
            exec_st.evt.set();

        // Done
        co_return {};
    }

    class receive_guard
    {
        multiplexer* obj_{};

    public:
        receive_guard() = default;
        explicit receive_guard(multiplexer& obj) noexcept : obj_(&obj) {}

        receive_guard(receive_guard&& rhs) noexcept : obj_(std::exchange(rhs.obj_, nullptr)) {}
        receive_guard(const receive_guard& rhs) = delete;
        receive_guard& operator=(receive_guard&& rhs) noexcept
        {
            if (this != &rhs)
            {
                // Release whatever we were holding before taking over rhs's slot
                if (obj_)
                    obj_->on_receiver_exit();
                obj_ = std::exchange(rhs.obj_, nullptr);
            }
            return *this;
        }
        receive_guard& operator=(const receive_guard& rhs) = delete;
        ~receive_guard()
        {
            if (obj_)
                obj_->on_receiver_exit();
        }

        // Is it our turn to read? Or did we get notified because
        // there are new cached notifications?
        bool is_reading() const { return obj_->receiver_reading_; }

        // Returns the number of ReadyForQuery messages that
        // should be read from previous abandoned requests.
        std::size_t previous_rfqs() const { return obj_->trailing_rfqs_; }

        // Reports that we have read a RFQ.
        // If the receiver exits by an exception, we can still know what state the connection is in.
        void report_rfq()
        {
            BOOST_ASSERT(obj_->trailing_rfqs_ > 0u);
            --obj_->trailing_rfqs_;
        }
    };

    // TODO: do we want this as an awaitable instead?
    boost::capy::task<boost::capy::results<receive_guard>> enter_receive()
    {
        // Wait until there is something for us
        while (true)
        {
            // Are we tearing down?
            if (stopped_)
                co_return {boost::capy::error::canceled, receive_guard{}};

            // Have we been notified because there are no more readers?
            if (active_tasks_.empty())
            {
                receiver_reading_ = active_tasks_.empty();
                co_return {std::error_code(), receive_guard{*this}};
            }

            // Have we been notified because there are cached notifications?
            if (!exec_notifications_.empty())
                co_return {std::error_code(), receive_guard{*this}};

            // Nothing yet. Wait
            if (auto [ec] = co_await receive_cv_.wait(); ec)
                co_return {ec, receive_guard{}};
        }
    }

    // Caches a notification read by an exec reader, so the receiver can pick it up
    void add_notification(const protocol::notification_response& notif)
    {
        exec_notifications_.push_back(notif);
        receive_cv_.notify_one();
    }

    // Hands over any cached notifications to output, returning true if there was any.
    // Swapping gives the caller the buffer that exec() filled, and exec() the caller's one
    bool take_notifications(notification_vector& output)
    {
        if (exec_notifications_.empty())
            return false;
        std::swap(exec_notifications_, output);
        exec_notifications_.clear();
        return true;
    }

    void clear_notifications() { exec_notifications_.clear(); }

    // Are there any exec readers waiting?
    bool has_exec_readers() const { return !active_tasks_.empty(); }

    // Resets all execution states in the task list
    void reset_exec_states()
    {
        // reset() unliks, so a range-for isn't safe
        while (!active_tasks_.empty())
            active_tasks_.front().reset();
    }

    std::size_t trailing_rfqs() const { return trailing_rfqs_; }

private:
    // Grants exclusive access to the write side
    boost::capy::async_mutex write_mtx_;

    // The list of active tasks that need access to the connection
    boost::intrusive::list<exec_state_impl> active_tasks_;

    // RFQs left over by the last task that run
    std::size_t trailing_rfqs_{};

    // Bytes left over by an incomplete write by a previous task
    std::vector<unsigned char> pending_write_;

    // Has the receiver acquired ownership of the reader?
    bool receiver_reading_{};

    // Notifications read by exec readers, waiting for a receiver to pick them up
    notification_vector exec_notifications_;

    // Notified when there are new cached notifications or the receiver
    // can attempt to read. At most one receiver waits on this at a time
    boost::capy::async_condition receive_cv_;

    // Are we stopped? Prevents further tasks from entering the multiplexer
    bool stopped_{};

    static inline std::size_t count_rfqs(const request& req)
    {
        return std::ranges::count_if(req.messages(), [](request_message_type type) {
            return type == request_message_type::query || type == request_message_type::sync;
        });
    }

    void on_both_exited(exec_state_impl& st)
    {
        // Setup
        auto it = active_tasks_.iterator_to(st);
        auto next = std::next(it);
        bool is_current_reader = it == active_tasks_.begin();

        // Unlock the write mutex if required
        if (st.excl == exclusivity::exclusive)
        {
            BOOST_ASSERT(write_mtx_.is_locked());
            write_mtx_.unlock();
        }

        // Compute the remaining RFQs. The reader might set read_rfqs to -1
        // to indicate that everything was read so we can skip this calculation
        // (common case fast)
        // TODO: I think this could technically overflow
        // if many requests are cancelled one after the other
        const std::size_t remaining_rfqs =
            (st.read_rfqs == static_cast<std::size_t>(-1)
                 ? 0u
                 : st.pending_rfqs + (st.request_committed() ? count_rfqs(st.get_request()) : 0u) -
                       st.read_rfqs);

        // Remove ourselves from the list
        active_tasks_.erase(it);

        // Update the leftover RFQ count
        (next == active_tasks_.end() ? trailing_rfqs_ : next->pending_rfqs) += remaining_rfqs;

        // If this is the current reader and there is a next reader, notify it.
        // Otherwise, let the receiver read loop run.
        if (is_current_reader)
            notify_next_reader();
    }

    void on_receiver_exit()
    {
        // If we were reading, we're no longer doing it, so notify any pending readers
        if (receiver_reading_ && !stopped_)
            notify_next_reader();
        receiver_reading_ = false;
    }

    void notify_next_reader()
    {
        if (!active_tasks_.empty())
            active_tasks_.front().evt.set();
        else
            receive_cv_.notify_one();
    }
};

}  // namespace nativepg::detail

#endif
