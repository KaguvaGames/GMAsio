// Asio: the GML API (generated declarations in code_gen/native/GMAsioInternal_native.h).
// Thin layer: checks arguments and handles, then calls the engine (asio_engine / asio_serial / asio_net).
#include "GMAsio_native.h"
#include "asio_engine.h"

#include <boost/version.hpp>

#include <algorithm>

using namespace gm::wire;
using namespace gm_structs;
using namespace gm_enums;
using ax::Err;
using ax::Kind;

#define ASIO_EXT_VERSION "0.1.0"

namespace
{
    ax::HandlePtr get(std::int32_t id, const char* fn)
    {
        ax::HandlePtr h = id > 0 ? ax::eng().find(id) : nullptr;
        if (!h) ax::set_error(std::string(fn) + ": invalid handle " + std::to_string(id));
        return h;
    }

    std::int32_t bad(Err e, const std::string& what)
    {
        ax::set_error(what);
        return ax::E(e);
    }

    bool is_listener(const ax::HandlePtr& h) { return h->kind == Kind::TcpListener || h->kind == Kind::WsServer; }

    // After GML read something: the next arrival sends a new Data event (call with h->m held)
    void after_read(const ax::HandlePtr& h) { h->data_notified = false; }

    std::int32_t queue_write(const ax::HandlePtr& h, std::string bytes, bool text, const char* fn)
    {
        if (is_listener(h)) return bad(Err::WrongType, std::string(fn) + ": a listener has no stream (use asio_broadcast)");
        if (h->kind == Kind::Udp) return bad(Err::WrongType, std::string(fn) + ": UDP needs a target (use asio_udp_send)");
        {
            std::lock_guard<std::mutex> lk(h->m);
            if (!h->open) return bad(Err::NotConnected, std::string(fn) + ": not connected / open");
        }
        const auto n = (std::int32_t)bytes.size();
        if (n == 0) return 0;
        auto data = std::make_shared<const std::string>(std::move(bytes));
        h->send_queue += n;
        ax::eng().post([h, data, text]() { h->write(data, text); });
        return n;
    }

    bool buffer_range(const GMBuffer& b, std::int32_t offset, std::int32_t size)
    {
        return offset >= 0 && size >= 0 && (std::uint64_t)offset + (std::uint64_t)size <= b.length();
    }

    std::int32_t broadcast(std::int32_t listener, std::string bytes, bool text, const char* fn)
    {
        auto h = get(listener, fn);
        if (!h) return ax::E(Err::InvalidHandle);
        if (!is_listener(h)) return bad(Err::WrongType, std::string(fn) + ": not a listener / server");
        auto data = std::make_shared<const std::string>(std::move(bytes));
        std::int32_t count = 0;
        for (auto& c : ax::eng().children(h->id))
        {
            {
                std::lock_guard<std::mutex> lk(c->m);
                if (!c->open) continue;
            }
            c->send_queue += (std::int64_t)data->size();
            ax::eng().post([c, data, text]() { c->write(data, text); });
            ++count;
        }
        return count;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Library
// ---------------------------------------------------------------------------------------------------------------------

std::string asio_get_version()
{
    return std::string("GMAsio " ASIO_EXT_VERSION " (Boost ") + std::to_string(BOOST_VERSION / 100000) + "." +
           std::to_string(BOOST_VERSION / 100 % 1000) + "." + std::to_string(BOOST_VERSION % 100) + ")";
}

std::string asio_last_error() { return ax::last_error(); }

void asio_shutdown()
{
    ax::serial_unwatch();
    ax::eng().shutdown();
}

// ---------------------------------------------------------------------------------------------------------------------
// Handles
// ---------------------------------------------------------------------------------------------------------------------

bool asio_is_valid(std::int32_t handle) { return handle > 0 && ax::eng().find(handle) != nullptr; }

std::int32_t asio_get_type(std::int32_t handle)
{
    auto h = handle > 0 ? ax::eng().find(handle) : nullptr;
    return h ? (std::int32_t)h->kind : 0;
}

AsioInfo asio_get_info(std::int32_t handle)
{
    AsioInfo i{};
    i.type = AsioHandleType::None;
    auto h = get(handle, "asio_get_info");
    if (!h) return i;
    i.type = h->kind;
    {
        std::lock_guard<std::mutex> lk(h->m);
        i.name = h->name;
        i.open = h->open;
        i.remote_address = h->remote_address;
        i.remote_port = h->remote_port;
        i.local_port = h->local_port;
        i.available = h->available_locked();
    }
    i.bytes_received = (double)h->bytes_received.load();
    i.bytes_sent = (double)h->bytes_sent.load();
    i.send_queue = (double)std::max<std::int64_t>(0, h->send_queue.load());
    if (is_listener(h))
        for (auto& c : ax::eng().children(h->id))
        {
            std::lock_guard<std::mutex> lk(c->m);
            if (c->open) ++i.connections;
        }
    return i;
}

std::int32_t asio_close(std::int32_t handle)
{
    auto h = handle > 0 ? ax::eng().take(handle) : nullptr;
    if (!h) return bad(Err::InvalidHandle, "asio_close: invalid handle " + std::to_string(handle));
    std::vector<ax::HandlePtr> kids;
    if (is_listener(h))
        for (auto& c : ax::eng().children(h->id))
            if (ax::eng().take(c->id)) kids.push_back(c);
    h->dead = true;
    for (auto& c : kids) c->dead = true;
    {
        std::lock_guard<std::mutex> lk(h->m);
        h->open = false;
    }
    ax::eng().post([h, kids]()
    {
        for (auto& c : kids) c->close_graceful();
        h->close_graceful();
        // Callbacks are dropped on the I/O thread, after the handlers that might still read them
        { std::lock_guard<std::mutex> lk(h->m); h->callback = nullptr; }
        for (auto& c : kids) { std::lock_guard<std::mutex> lk(c->m); c->callback = nullptr; }
    });
    return ax::E(Err::Ok);
}

std::int32_t asio_available(std::int32_t handle)
{
    auto h = get(handle, "asio_available");
    if (!h) return ax::E(Err::InvalidHandle);
    std::lock_guard<std::mutex> lk(h->m);
    return h->available_locked();
}

std::int32_t asio_read(std::int32_t handle, GMBuffer buffer, std::int32_t offset, std::int32_t size)
{
    auto h = get(handle, "asio_read");
    if (!h) return ax::E(Err::InvalidHandle);
    if (!buffer_range(buffer, offset, size)) return bad(Err::InvalidArgument, "asio_read: offset / size outside the buffer");
    auto* dst = static_cast<char*>(buffer.data()) + offset;
    std::lock_guard<std::mutex> lk(h->m);
    if (h->message_based)
    {
        if (h->messages.empty()) return 0;
        auto& msg = h->messages.front();
        if ((std::int32_t)msg.data.size() > size)
        {
            ax::set_error("asio_read: the next message is " + std::to_string(msg.data.size()) + " bytes");
            return ax::E(Err::BufferTooSmall);
        }
        std::copy(msg.data.begin(), msg.data.end(), dst);
        auto n = (std::int32_t)msg.data.size();
        h->last_read = std::move(msg);
        h->has_last_read = true;
        h->messages.pop_front();
        after_read(h);
        return n;
    }
    auto n = (std::int32_t)std::min<std::size_t>(h->rx.size(), (std::size_t)size);
    std::copy(h->rx.begin(), h->rx.begin() + n, dst);
    h->rx.erase(0, (std::size_t)n);
    after_read(h);
    return n;
}

std::string asio_read_string(std::int32_t handle)
{
    auto h = get(handle, "asio_read_string");
    if (!h) return {};
    std::lock_guard<std::mutex> lk(h->m);
    std::string out;
    if (h->message_based)
    {
        if (h->messages.empty()) return {};
        out = h->messages.front().data;
        h->last_read = std::move(h->messages.front());
        h->has_last_read = true;
        h->messages.pop_front();
    }
    else
        out.swap(h->rx);
    after_read(h);
    return out;
}

bool asio_has_line(std::int32_t handle, std::string_view delimiter)
{
    auto h = get(handle, "asio_has_line");
    if (!h || delimiter.empty() || h->message_based) return false;
    std::lock_guard<std::mutex> lk(h->m);
    return h->rx.find(delimiter) != std::string::npos;
}

std::string asio_read_line(std::int32_t handle, std::string_view delimiter)
{
    auto h = get(handle, "asio_read_line");
    if (!h) return {};
    if (delimiter.empty()) { ax::set_error("asio_read_line: empty delimiter"); return {}; }
    if (h->message_based) { ax::set_error("asio_read_line: not a stream (use asio_read_string)"); return {}; }
    std::lock_guard<std::mutex> lk(h->m);
    auto p = h->rx.find(delimiter);
    if (p == std::string::npos) return {};
    std::string line = h->rx.substr(0, p);
    h->rx.erase(0, p + delimiter.size());
    after_read(h);
    return line;
}

std::int32_t asio_next_message_size(std::int32_t handle)
{
    auto h = get(handle, "asio_next_message_size");
    if (!h) return ax::E(Err::InvalidHandle);
    std::lock_guard<std::mutex> lk(h->m);
    if (!h->message_based) return (std::int32_t)h->rx.size();
    return h->messages.empty() ? 0 : (std::int32_t)h->messages.front().data.size();
}

std::int32_t asio_write(std::int32_t handle, GMBuffer buffer, std::int32_t offset, std::int32_t size)
{
    auto h = get(handle, "asio_write");
    if (!h) return ax::E(Err::InvalidHandle);
    if (!buffer_range(buffer, offset, size)) return bad(Err::InvalidArgument, "asio_write: offset / size outside the buffer");
    const char* src = static_cast<const char*>(buffer.data()) + offset;
    return queue_write(h, std::string(src, (std::size_t)size), false, "asio_write");
}

std::int32_t asio_write_string(std::int32_t handle, std::string_view text)
{
    auto h = get(handle, "asio_write_string");
    if (!h) return ax::E(Err::InvalidHandle);
    return queue_write(h, std::string(text), true, "asio_write_string");
}

std::int32_t asio_broadcast_string(std::int32_t listener, std::string_view text)
{
    return broadcast(listener, std::string(text), true, "asio_broadcast_string");
}

std::int32_t asio_broadcast(std::int32_t listener, GMBuffer buffer, std::int32_t offset, std::int32_t size)
{
    if (!buffer_range(buffer, offset, size)) return bad(Err::InvalidArgument, "asio_broadcast: offset / size outside the buffer");
    return broadcast(listener, std::string(static_cast<const char*>(buffer.data()) + offset, (std::size_t)size), false, "asio_broadcast");
}

// ---------------------------------------------------------------------------------------------------------------------
// Serial
// ---------------------------------------------------------------------------------------------------------------------

std::vector<AsioSerialPortInfo> asio_serial_list()
{
    try { return ax::serial_enumerate(); }
    catch (const std::exception& e) { ax::set_error(std::string("asio_serial_list: ") + e.what()); return {}; }
}

std::int32_t asio_serial_watch(const GMFunction& callback)
{
    if (!callback) return bad(Err::InvalidArgument, "asio_serial_watch: no callback");
    return ax::serial_watch(callback);
}

std::int32_t asio_serial_unwatch()
{
    ax::serial_unwatch();
    return ax::E(Err::Ok);
}

std::int32_t asio_serial_open(std::string_view port, const std::optional<AsioSerialSettings>& settings, const GMFunction& callback)
{
    ax::SerialConfig cfg;
    if (settings) cfg = ax::to_config(*settings);
    return ax::serial_open(std::string(port), cfg, callback);
}

std::int32_t asio_serial_configure(std::int32_t handle, const AsioSerialSettings& settings)
{
    auto h = get(handle, "asio_serial_configure");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::serial_configure(h, ax::to_config(settings));
}

std::int32_t asio_serial_set_dtr(std::int32_t handle, bool state)
{
    auto h = get(handle, "asio_serial_set_dtr");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::serial_set_line(h, true, state);
}

std::int32_t asio_serial_set_rts(std::int32_t handle, bool state)
{
    auto h = get(handle, "asio_serial_set_rts");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::serial_set_line(h, false, state);
}

std::int32_t asio_serial_send_break(std::int32_t handle, std::int32_t milliseconds)
{
    auto h = get(handle, "asio_serial_send_break");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::serial_send_break(h, milliseconds);
}

std::optional<AsioSerialSignals> asio_serial_get_signals(std::int32_t handle)
{
    auto h = get(handle, "asio_serial_get_signals");
    if (!h) return std::nullopt;
    return ax::serial_signals(h);
}

std::int32_t asio_serial_purge(std::int32_t handle, AsioPurge which)
{
    auto h = get(handle, "asio_serial_purge");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::serial_purge(h, (int)which);
}

std::int32_t asio_serial_create_virtual(const GMFunction& callback) { return ax::serial_create_virtual(callback); }

std::int32_t asio_serial_request(std::int32_t, std::int32_t, const GMFunction& callback)
{
    // Only the browser asks the user for a port; native ports open without asking
    return ax::fail_create(callback, Err::Unsupported, "asio_serial_request: only HTML5 (Web Serial) asks for ports; here every port opens directly");
}

// ---------------------------------------------------------------------------------------------------------------------
// TCP / UDP / DNS / WebSocket
// ---------------------------------------------------------------------------------------------------------------------

std::int32_t asio_tcp_connect(std::string_view host, std::int32_t port, const GMFunction& callback)
{
    return ax::tcp_connect(std::string(host), port, callback);
}

std::int32_t asio_tcp_listen(std::int32_t port, const std::optional<AsioSocketOptions>& options, const GMFunction& callback)
{
    return ax::tcp_listen(port, ax::to_opts(options), callback);
}

std::int32_t asio_tcp_set_no_delay(std::int32_t handle, bool enabled)
{
    auto h = get(handle, "asio_tcp_set_no_delay");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::tcp_set_no_delay(h, enabled);
}

std::int32_t asio_udp_open(std::int32_t port, const std::optional<AsioSocketOptions>& options, const GMFunction& callback)
{
    return ax::udp_open(port, ax::to_opts(options), callback);
}

std::int32_t asio_udp_send(std::int32_t handle, std::string_view host, std::int32_t port, GMBuffer buffer, std::int32_t offset, std::int32_t size)
{
    auto h = get(handle, "asio_udp_send");
    if (!h) return ax::E(Err::InvalidHandle);
    if (!buffer_range(buffer, offset, size)) return bad(Err::InvalidArgument, "asio_udp_send: offset / size outside the buffer");
    return ax::udp_send(h, std::string(host), port, std::make_shared<const std::string>(static_cast<const char*>(buffer.data()) + offset, (std::size_t)size));
}

std::int32_t asio_udp_send_string(std::int32_t handle, std::string_view host, std::int32_t port, std::string_view text)
{
    auto h = get(handle, "asio_udp_send_string");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::udp_send(h, std::string(host), port, std::make_shared<const std::string>(text));
}

std::optional<AsioEndpoint> asio_udp_last_sender(std::int32_t handle)
{
    auto h = get(handle, "asio_udp_last_sender");
    if (!h) return std::nullopt;
    std::lock_guard<std::mutex> lk(h->m);
    if (h->kind != Kind::Udp || !h->has_last_read) return std::nullopt;
    return AsioEndpoint{h->last_read.address, h->last_read.port};
}

std::int32_t asio_udp_join_group(std::int32_t handle, std::string_view group)
{
    auto h = get(handle, "asio_udp_join_group");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::udp_group(h, std::string(group), true);
}

std::int32_t asio_udp_leave_group(std::int32_t handle, std::string_view group)
{
    auto h = get(handle, "asio_udp_leave_group");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::udp_group(h, std::string(group), false);
}

std::int32_t asio_udp_set_multicast_loopback(std::int32_t handle, bool enabled)
{
    auto h = get(handle, "asio_udp_set_multicast_loopback");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::udp_multicast_loop(h, enabled);
}

std::int32_t asio_udp_set_multicast_ttl(std::int32_t handle, std::int32_t ttl)
{
    auto h = get(handle, "asio_udp_set_multicast_ttl");
    if (!h) return ax::E(Err::InvalidHandle);
    return ax::udp_multicast_ttl(h, ttl);
}

std::int32_t asio_resolve(std::string_view host, const GMFunction& callback) { return ax::resolve(std::string(host), callback); }

std::int32_t asio_ws_connect(std::string_view url, const GMFunction& callback) { return ax::ws_connect(std::string(url), callback); }

std::int32_t asio_ws_listen(std::int32_t port, const std::optional<AsioSocketOptions>& options, const GMFunction& callback)
{
    return ax::ws_listen(port, ax::to_opts(options), callback);
}

bool asio_ws_last_was_text(std::int32_t handle)
{
    auto h = get(handle, "asio_ws_last_was_text");
    if (!h) return false;
    std::lock_guard<std::mutex> lk(h->m);
    return h->kind == Kind::WsClient && h->has_last_read && h->last_read.text;
}
