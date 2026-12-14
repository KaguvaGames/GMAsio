// Asio extension: the engine behind the GML API.
//  - One io_context, run by one I/O thread (started on first use, stopped by asio_shutdown).
//  - Every serial port / socket / server is a Handle in one table, keyed by an int id (> 0, never reused).
//  - Received bytes wait in the handle's queue (mutex-guarded) until GML reads them on the main thread.
//  - Events go to the handle's GMFunction; GMFunction::call is thread-safe and delivered by ExtensionCore next frame.
#pragma once

#include "native/GMAsioInternal_native.h"

#include <boost/asio.hpp>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace ax
{
    namespace net = boost::asio;
    using Err = gm_enums::AsioError;
    using Kind = gm_enums::AsioHandleType;
    using EvType = gm_enums::AsioEventType;
    using gm::wire::GMFunction;

    inline std::int32_t E(Err e) { return static_cast<std::int32_t>(e); }

    // The last failure, readable from GML (asio_last_error)
    void set_error(const std::string& what);
    std::string last_error();

    // Maps an OS / Asio error to the closest AsioError
    Err map_error(const boost::system::error_code& ec, Err fallback);

    // One received message (UDP datagram / WebSocket message)
    struct Message
    {
        std::string data;
        bool text = false;
        std::string address;
        int port = 0;
    };

    // Bytes waiting to be sent
    using OutBytes = std::shared_ptr<const std::string>;

    class Handle : public std::enable_shared_from_this<Handle>
    {
    public:
        Handle(Kind k, GMFunction cb) : kind(k), callback(std::move(cb)) {}
        virtual ~Handle() = default;

        const Kind kind;
        std::int32_t id = 0;
        std::int32_t parent = 0;   // the listener / server that accepted it

        // --- set once before the handle is published, or under `m` ---
        std::mutex m;
        GMFunction callback;
        std::string name;
        std::string remote_address;
        int remote_port = 0;
        int local_port = 0;
        bool open = false;          // connected / open / listening
        bool message_based = false; // UDP / WebSocket: keep message boundaries

        // Received data (guarded by m)
        std::string rx;                 // streams
        std::deque<Message> messages;   // message handles
        bool data_notified = false;     // a Data event was sent and nothing was read since
        Message last_read;              // UDP sender / WebSocket text flag of the message read last
        bool has_last_read = false;

        std::atomic<std::uint64_t> bytes_received{0};
        std::atomic<std::uint64_t> bytes_sent{0};
        std::atomic<std::int64_t> send_queue{0};

        // Set when GML closed it (or shutdown): no more events, handlers stop
        std::atomic<bool> dead{false};

        // --- I/O thread side ---
        virtual void start() {}                       // begin reading
        virtual void write(OutBytes data, bool text) { (void)data; (void)text; } // queue + send
        virtual void close_now() {}                   // close the OS object at once
        virtual void close_graceful() { close_now(); } // flush what is queued, then close

        // Events (any thread)
        void emit(gm_structs::AsioEvent ev);
        void emit_simple(EvType t, Err err = Err::Ok, const std::string& msg = {});
        // Received data: appends and sends a Data event if none is pending
        void push_stream(const char* data, std::size_t n);
        void push_message(Message msg);
        // The other side closed / the device went away
        void on_closed(const boost::system::error_code& ec);

        int available_locked() const
        {
            return message_based ? (int)messages.size() : (int)rx.size();
        }
    };

    using HandlePtr = std::shared_ptr<Handle>;

    class Engine
    {
    public:
        static Engine& get();

        net::io_context& io() { return io_; }

        // Starts the I/O thread if it is not running
        void ensure_running();
        // Closes every handle, stops the I/O thread, drops every callback
        void shutdown();

        // Handle table
        std::int32_t add(const HandlePtr& h);
        HandlePtr find(std::int32_t id);
        HandlePtr take(std::int32_t id); // removes it from the table
        std::vector<HandlePtr> children(std::int32_t parent);
        std::vector<HandlePtr> all();

        // Runs fn on the I/O thread and waits for it (max ~5 s). Returns false on timeout.
        bool run_sync(const std::function<void()>& fn);
        // Runs fn on the I/O thread later
        void post(std::function<void()> fn);

        bool on_io_thread() const { return std::this_thread::get_id() == io_thread_id_; }

    private:
        Engine() = default;
        net::io_context io_;
        std::optional<net::executor_work_guard<net::io_context::executor_type>> work_;
        std::thread thread_;
        std::thread::id io_thread_id_;
        std::mutex run_m_;
        bool running_ = false;

        std::mutex hm_;
        std::map<std::int32_t, HandlePtr> handles_;
        std::int32_t next_id_ = 1;
    };

    inline Engine& eng() { return Engine::get(); }

    // --- factories (implemented in asio_serial.cpp / asio_net.cpp / asio_ws.cpp) ---
    struct SerialConfig
    {
        std::optional<int> baud, data_bits, parity, stop_bits, flow;
        std::optional<bool> dtr, rts;
    };
    SerialConfig to_config(const gm_structs::AsioSerialSettings& s);

    std::int32_t serial_open(const std::string& port, const SerialConfig& cfg, GMFunction cb);
    std::int32_t serial_configure(const HandlePtr& h, const SerialConfig& cfg);
    std::int32_t serial_set_line(const HandlePtr& h, bool dtr, bool state);
    std::int32_t serial_send_break(const HandlePtr& h, int ms);
    std::optional<gm_structs::AsioSerialSignals> serial_signals(const HandlePtr& h);
    std::int32_t serial_purge(const HandlePtr& h, int which);
    std::int32_t serial_create_virtual(GMFunction cb);

    std::vector<gm_structs::AsioSerialPortInfo> serial_enumerate();  // asio_serial_list (per OS)
    std::vector<std::string> serial_enumerate_names();             // cheap: names only (hot-plug)
    std::int32_t serial_watch(GMFunction cb);
    void serial_unwatch();

    struct SocketOpts
    {
        std::string address;
        std::optional<bool> reuse, broadcast, no_delay;
        std::optional<int> max_message;
    };
    SocketOpts to_opts(const std::optional<gm_structs::AsioSocketOptions>& o);

    std::int32_t tcp_connect(const std::string& host, int port, GMFunction cb);
    std::int32_t tcp_listen(int port, const SocketOpts& o, GMFunction cb);
    std::int32_t tcp_set_no_delay(const HandlePtr& h, bool on);

    std::int32_t udp_open(int port, const SocketOpts& o, GMFunction cb);
    std::int32_t udp_send(const HandlePtr& h, const std::string& host, int port, OutBytes data);
    std::int32_t udp_group(const HandlePtr& h, const std::string& group, bool join);
    std::int32_t udp_multicast_loop(const HandlePtr& h, bool on);
    std::int32_t udp_multicast_ttl(const HandlePtr& h, int ttl);

    std::int32_t resolve(const std::string& host, GMFunction cb);

    std::int32_t ws_connect(const std::string& url, GMFunction cb);
    std::int32_t ws_listen(int port, const SocketOpts& o, GMFunction cb);

    // A creation call failed before a handle existed: report it (sync error + exactly one Error event)
    std::int32_t fail_create(const GMFunction& cb, Err err, const std::string& what);
}
