// A Handle over any Asio byte stream (serial_port, tcp::socket, posix::stream_descriptor): read loop + write queue.
#pragma once

#include "asio_engine.h"

#include <array>

namespace ax
{
    template<class Stream>
    class StreamHandle : public Handle
    {
    public:
        template<class... A>
        StreamHandle(Kind k, GMFunction cb, A&&... args) : Handle(k, std::move(cb)), stream(std::forward<A>(args)...) {}

        Stream stream;

        void start() override { read_some(); }

        void write(OutBytes data, bool /*text*/) override
        {
            if (closed_) return;
            txq_.push_back(std::move(data));
            if (txq_.size() == 1) write_next();
        }

        void close_graceful() override
        {
            closing_ = true;
            if (txq_.empty()) close_now();
        }

        void close_now() override
        {
            if (closed_) return;
            closed_ = true;
            boost::system::error_code ec;
            on_before_close();
            stream.close(ec);
            send_queue = 0;
            txq_.clear();
        }

    protected:
        virtual void on_before_close() {}

        // A read failed (unplugged / peer closed / I/O error)
        virtual void on_read_error(const boost::system::error_code& ec)
        {
            on_closed(ec);
            close_now();
        }

        void read_some()
        {
            auto self = std::static_pointer_cast<StreamHandle>(shared_from_this());
            stream.async_read_some(net::buffer(buf_), [self](const boost::system::error_code& ec, std::size_t n)
            {
                if (n) self->push_stream(self->buf_.data(), n);
                if (ec)
                {
                    if (ec == net::error::operation_aborted || self->closed_) return;
                    self->on_read_error(ec);
                    return;
                }
                if (!self->closed_) self->read_some();
            });
        }

        void write_next()
        {
            if (txq_.empty())
            {
                if (closing_) close_now();
                return;
            }
            auto self = std::static_pointer_cast<StreamHandle>(shared_from_this());
            OutBytes front = txq_.front();
            net::async_write(stream, net::buffer(*front), [self, front](const boost::system::error_code& ec, std::size_t n)
            {
                self->bytes_sent += n;
                self->send_queue -= (std::int64_t)front->size();
                if (!self->txq_.empty()) self->txq_.pop_front();
                if (ec)
                {
                    if (ec == net::error::operation_aborted || self->closed_) return;
                    self->txq_.clear();
                    self->send_queue = 0;
                    self->on_read_error(ec);
                    return;
                }
                self->write_next();
            });
        }

        std::array<char, 16384> buf_{};
        std::deque<OutBytes> txq_;
        bool closing_ = false;
        bool closed_ = false;
    };
}
