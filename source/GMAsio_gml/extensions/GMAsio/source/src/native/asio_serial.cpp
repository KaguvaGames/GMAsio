// Serial ports: open / configure / lines / break / purge (Asio serial_port + the OS calls Asio does not wrap),
// virtual ports (POSIX pseudo terminals) and hot-plug watching.
#include "asio_stream.h"

#include <algorithm>
#include <set>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <cstdlib>
#if defined(__APPLE__)
#include <IOKit/serial/ioss.h>
#endif
#endif

namespace ax
{
#if defined(__linux__)
    bool linux_set_custom_baud(int fd, int baud); // asio_baud_linux.cpp
#endif
    void virtual_port_forget(const std::string& name);
    std::vector<std::string> virtual_port_names();

    SerialConfig to_config(const gm_structs::AsioSerialSettings& s)
    {
        SerialConfig c;
        c.baud = s.baud_rate;
        c.data_bits = s.data_bits;
        if (s.parity) c.parity = (int)*s.parity;
        if (s.stop_bits) c.stop_bits = (int)*s.stop_bits;
        if (s.flow_control) c.flow = (int)*s.flow_control;
        c.dtr = s.dtr;
        c.rts = s.rts;
        return c;
    }

    class SerialHandle : public StreamHandle<net::serial_port>
    {
    public:
        explicit SerialHandle(GMFunction cb) : StreamHandle(Kind::Serial, std::move(cb), eng().io()) {}
    };

    // The device end of a virtual port: the pty master (+ the slave kept open so reads never fail with EIO)
#ifndef _WIN32
    class VirtualHandle : public StreamHandle<net::posix::stream_descriptor>
    {
    public:
        explicit VirtualHandle(GMFunction cb) : StreamHandle(Kind::VirtualSerial, std::move(cb), eng().io()) {}
        int slave_fd = -1;

    protected:
        void on_before_close() override
        {
            if (slave_fd >= 0) ::close(slave_fd);
            slave_fd = -1;
            virtual_port_forget(name);
        }
        void on_read_error(const boost::system::error_code& ec) override
        {
            // EIO on a master means "nobody has the other end open" on some systems: wait and read again
            if (ec.value() == EIO && !closed_)
            {
                auto self = std::static_pointer_cast<VirtualHandle>(shared_from_this());
                auto t = std::make_shared<net::steady_timer>(eng().io(), std::chrono::milliseconds(50));
                t->async_wait([self, t](const boost::system::error_code& e) { if (!e && !self->closed_) self->read_some(); });
                return;
            }
            StreamHandle::on_read_error(ec);
        }
    };
#endif

    namespace
    {
        std::shared_ptr<SerialHandle> as_serial(const HandlePtr& h)
        {
            return h && h->kind == Kind::Serial ? std::static_pointer_cast<SerialHandle>(h) : nullptr;
        }

        std::int32_t apply_config(net::serial_port& port, const SerialConfig& cfg, std::string& what)
        {
            using sp = net::serial_port_base;
            boost::system::error_code ec;
            if (cfg.baud)
            {
                if (*cfg.baud <= 0) { what = "baud_rate must be > 0"; return E(Err::InvalidArgument); }
                port.set_option(sp::baud_rate((unsigned)*cfg.baud), ec);
#ifndef _WIN32
                if (ec)
                {
                    // Asio only knows the POSIX speeds; others (250000, 1000000...) need the OS's own call
                    bool ok = false;
#if defined(__APPLE__)
                    speed_t speed = (speed_t)*cfg.baud;
                    ok = ::ioctl(port.native_handle(), IOSSIOSPEED, &speed) == 0;
#elif defined(__linux__)
                    ok = linux_set_custom_baud(port.native_handle(), *cfg.baud);
#endif
                    if (ok) ec.clear();
                }
#endif
                if (ec) { what = "baud rate " + std::to_string(*cfg.baud) + ": " + ec.message(); return E(Err::InvalidArgument); }
            }
            if (cfg.data_bits)
            {
                if (*cfg.data_bits < 5 || *cfg.data_bits > 8) { what = "data_bits must be 5..8"; return E(Err::InvalidArgument); }
                port.set_option(sp::character_size((unsigned)*cfg.data_bits), ec);
                if (ec) { what = "data bits: " + ec.message(); return E(Err::InvalidArgument); }
            }
            if (cfg.parity)
            {
                const int p = *cfg.parity;
                if (p < 0 || p > 2) { what = "parity must be an AsioParity"; return E(Err::InvalidArgument); }
                port.set_option(sp::parity(p == 1 ? sp::parity::odd : p == 2 ? sp::parity::even : sp::parity::none), ec);
                if (ec) { what = "parity: " + ec.message(); return E(Err::InvalidArgument); }
            }
            if (cfg.stop_bits)
            {
                const int s = *cfg.stop_bits;
                if (s < 0 || s > 2) { what = "stop_bits must be an AsioStopBits"; return E(Err::InvalidArgument); }
                port.set_option(sp::stop_bits(s == 1 ? sp::stop_bits::onepointfive : s == 2 ? sp::stop_bits::two : sp::stop_bits::one), ec);
                if (ec) { what = "stop bits: " + ec.message(); return E(Err::InvalidArgument); }
            }
            if (cfg.flow)
            {
                const int f = *cfg.flow;
                if (f < 0 || f > 2) { what = "flow_control must be an AsioFlowControl"; return E(Err::InvalidArgument); }
                port.set_option(sp::flow_control(f == 1 ? sp::flow_control::software : f == 2 ? sp::flow_control::hardware : sp::flow_control::none), ec);
                if (ec) { what = "flow control: " + ec.message(); return E(Err::InvalidArgument); }
            }
            return E(Err::Ok);
        }

        bool set_line(net::serial_port& port, bool dtr, bool state)
        {
#ifdef _WIN32
            DWORD fn = dtr ? (state ? SETDTR : CLRDTR) : (state ? SETRTS : CLRRTS);
            return EscapeCommFunction(port.native_handle(), fn) != 0;
#else
            int bit = dtr ? TIOCM_DTR : TIOCM_RTS;
            return ::ioctl(port.native_handle(), state ? TIOCMBIS : TIOCMBIC, &bit) == 0;
#endif
        }
    }

    std::int32_t serial_open(const std::string& port, const SerialConfig& cfg, GMFunction cb)
    {
        if (port.empty()) return fail_create(cb, Err::InvalidArgument, "asio_serial_open: empty port name");
        eng().ensure_running();
        auto h = std::make_shared<SerialHandle>(cb);
        boost::system::error_code ec;
        h->stream.open(port, ec);
        if (ec)
        {
            Err e = map_error(ec, Err::OpenFailed);
            return fail_create(cb, e, "cannot open " + port + ": " + ec.message());
        }
        // Defaults: 9600 8N1, no flow control; then what the caller set
        SerialConfig all = cfg;
        if (!all.baud) all.baud = 9600;
        if (!all.data_bits) all.data_bits = 8;
        if (!all.parity) all.parity = 0;
        if (!all.stop_bits) all.stop_bits = 0;
        if (!all.flow) all.flow = 0;
        std::string what;
        std::int32_t r = apply_config(h->stream, all, what);
        if (r != E(Err::Ok))
        {
            h->stream.close(ec);
            return fail_create(cb, (Err)r, "asio_serial_open " + port + ": " + what);
        }
        if (cfg.dtr) set_line(h->stream, true, *cfg.dtr);
        if (cfg.rts) set_line(h->stream, false, *cfg.rts);
        h->name = port;
        h->open = true;
        eng().add(h);
        h->emit_simple(EvType::Connected);
        eng().post([h]() { h->start(); });
        return h->id;
    }

    std::int32_t serial_configure(const HandlePtr& hp, const SerialConfig& cfg)
    {
        auto h = as_serial(hp);
        if (!h) { set_error("asio_serial_configure: not a serial port handle"); return E(hp ? Err::WrongType : Err::InvalidHandle); }
        std::int32_t r = E(Err::Ok);
        std::string what;
        if (!eng().run_sync([&]() { r = apply_config(h->stream, cfg, what); })) { set_error("I/O thread busy"); return E(Err::Busy); }
        if (r == E(Err::Ok))
        {
            if (cfg.dtr && !set_line(h->stream, true, *cfg.dtr)) { set_error("cannot set DTR"); r = E(Err::IoFailed); }
            if (cfg.rts && !set_line(h->stream, false, *cfg.rts)) { set_error("cannot set RTS"); r = E(Err::IoFailed); }
        }
        else set_error("asio_serial_configure: " + what);
        return r;
    }

    std::int32_t serial_set_line(const HandlePtr& hp, bool dtr, bool state)
    {
        auto h = as_serial(hp);
        if (!h) { set_error("not a serial port handle"); return E(hp ? Err::WrongType : Err::InvalidHandle); }
        if (!h->stream.is_open()) { set_error("port is closed"); return E(Err::NotConnected); }
        if (!set_line(h->stream, dtr, state))
        {
            set_error(std::string("cannot set ") + (dtr ? "DTR" : "RTS") + " (the driver may not have that line)");
            return E(Err::Unsupported);
        }
        return E(Err::Ok);
    }

    std::int32_t serial_send_break(const HandlePtr& hp, int ms)
    {
        auto h = as_serial(hp);
        if (!h) { set_error("not a serial port handle"); return E(hp ? Err::WrongType : Err::InvalidHandle); }
        if (ms <= 0 || ms > 10000) { set_error("milliseconds must be 1..10000"); return E(Err::InvalidArgument); }
        bool ok = false;
        eng().run_sync([&]()
        {
            if (!h->stream.is_open()) return;
#ifdef _WIN32
            ok = SetCommBreak(h->stream.native_handle()) != 0;
#else
            ok = ::ioctl(h->stream.native_handle(), TIOCSBRK) == 0;
#endif
            if (!ok) return;
            auto t = std::make_shared<net::steady_timer>(eng().io(), std::chrono::milliseconds(ms));
            t->async_wait([h, t](const boost::system::error_code&)
            {
                if (!h->stream.is_open()) return;
#ifdef _WIN32
                ClearCommBreak(h->stream.native_handle());
#else
                ::ioctl(h->stream.native_handle(), TIOCCBRK);
#endif
            });
        });
        if (!ok) { set_error("cannot send a break on this port"); return E(Err::Unsupported); }
        return E(Err::Ok);
    }

    std::optional<gm_structs::AsioSerialSignals> serial_signals(const HandlePtr& hp)
    {
        auto h = as_serial(hp);
        if (!h) { set_error("not a serial port handle"); return std::nullopt; }
        if (!h->stream.is_open()) { set_error("port is closed"); return std::nullopt; }
        gm_structs::AsioSerialSignals s{};
#ifdef _WIN32
        DWORD st = 0;
        if (!GetCommModemStatus(h->stream.native_handle(), &st)) { set_error("this port has no modem lines"); return std::nullopt; }
        s.cts = (st & MS_CTS_ON) != 0;
        s.dsr = (st & MS_DSR_ON) != 0;
        s.ri = (st & MS_RING_ON) != 0;
        s.cd = (st & MS_RLSD_ON) != 0;
#else
        int st = 0;
        if (::ioctl(h->stream.native_handle(), TIOCMGET, &st) != 0) { set_error("this port has no modem lines"); return std::nullopt; }
        s.cts = (st & TIOCM_CTS) != 0;
        s.dsr = (st & TIOCM_DSR) != 0;
        s.ri = (st & TIOCM_RI) != 0;
        s.cd = (st & TIOCM_CD) != 0;
#endif
        return s;
    }

    std::int32_t serial_purge(const HandlePtr& hp, int which)
    {
        if (!hp) { set_error("invalid handle"); return E(Err::InvalidHandle); }
        if (which < 1 || which > 3) { set_error("which must be an AsioPurge"); return E(Err::InvalidArgument); }
        if (which & 1)
        {
            std::lock_guard<std::mutex> lk(hp->m);
            hp->rx.clear();
            hp->data_notified = false;
        }
        if (hp->kind == Kind::Serial)
        {
            auto h = as_serial(hp);
            if (!h->stream.is_open()) { set_error("port is closed"); return E(Err::NotConnected); }
#ifdef _WIN32
            DWORD f = ((which & 1) ? PURGE_RXCLEAR : 0) | ((which & 2) ? PURGE_TXCLEAR : 0);
            PurgeComm(h->stream.native_handle(), f);
#else
            ::tcflush(h->stream.native_handle(), which == 3 ? TCIOFLUSH : which == 1 ? TCIFLUSH : TCOFLUSH);
#endif
            return E(Err::Ok);
        }
        if (hp->kind == Kind::VirtualSerial) return E(Err::Ok);
        set_error("not a serial port handle");
        return E(Err::WrongType);
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Virtual ports
    // -----------------------------------------------------------------------------------------------------------------
    namespace
    {
        std::mutex g_virtual_m;
        std::set<std::string> g_virtual_names; // shown by asio_serial_list / the watcher
    }

    std::vector<std::string> virtual_port_names()
    {
        std::lock_guard<std::mutex> lk(g_virtual_m);
        return {g_virtual_names.begin(), g_virtual_names.end()};
    }

    void virtual_port_forget(const std::string& name)
    {
        std::lock_guard<std::mutex> lk(g_virtual_m);
        g_virtual_names.erase(name);
    }

    std::int32_t serial_create_virtual(GMFunction cb)
    {
#ifdef _WIN32
        return fail_create(cb, Err::Unsupported, "asio_serial_create_virtual: Windows has no pseudo terminals (install a null-modem driver such as com0com)");
#else
        eng().ensure_running();
        int m = ::posix_openpt(O_RDWR | O_NOCTTY);
        if (m < 0) return fail_create(cb, Err::OpenFailed, "posix_openpt failed");
        if (::grantpt(m) != 0 || ::unlockpt(m) != 0)
        {
            ::close(m);
            return fail_create(cb, Err::OpenFailed, "grantpt / unlockpt failed");
        }
        const char* sn = ::ptsname(m);
        std::string slave = sn ? sn : "";
        int s = slave.empty() ? -1 : ::open(slave.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (s < 0)
        {
            ::close(m);
            return fail_create(cb, Err::OpenFailed, "cannot open the pty slave " + slave);
        }
        // Raw on both ends: no echo, no line editing, no CR/LF translation
        termios t{};
        if (::tcgetattr(s, &t) == 0) { ::cfmakeraw(&t); ::tcsetattr(s, TCSANOW, &t); }
        if (::tcgetattr(m, &t) == 0) { ::cfmakeraw(&t); ::tcsetattr(m, TCSANOW, &t); }
        ::fcntl(m, F_SETFL, ::fcntl(m, F_GETFL) | O_NONBLOCK);

        auto h = std::make_shared<VirtualHandle>(cb);
        boost::system::error_code ec;
        h->stream.assign(m, ec);
        if (ec)
        {
            ::close(m);
            ::close(s);
            return fail_create(cb, Err::OpenFailed, "cannot watch the pty: " + ec.message());
        }
        h->slave_fd = s;
        h->name = slave;
        h->open = true;
        {
            std::lock_guard<std::mutex> lk(g_virtual_m);
            g_virtual_names.insert(slave);
        }
        eng().add(h);
        h->emit_simple(EvType::Connected);
        eng().post([h]() { h->start(); });
        return h->id;
#endif
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Hot-plug: a thread compares the port names twice a second
    // -----------------------------------------------------------------------------------------------------------------
    namespace
    {
        std::mutex g_watch_m;
        std::condition_variable g_watch_cv;
        std::thread g_watch_thread;
        bool g_watch_stop = false;
        GMFunction g_watch_cb;

        std::set<std::string> current_names()
        {
            std::set<std::string> s;
            for (auto& n : serial_enumerate_names()) s.insert(n);
            for (auto& n : virtual_port_names()) s.insert(n);
            return s;
        }

        void watch_loop(std::set<std::string> known)
        {
            std::unique_lock<std::mutex> lk(g_watch_m);
            while (!g_watch_stop)
            {
                g_watch_cv.wait_for(lk, std::chrono::milliseconds(500), [] { return g_watch_stop; });
                if (g_watch_stop) break;
                lk.unlock();
                std::set<std::string> now;
                try { now = current_names(); } catch (...) { now = known; }
                std::vector<std::pair<EvType, std::string>> evs;
                for (auto& n : now) if (!known.count(n)) evs.emplace_back(EvType::PortAdded, n);
                for (auto& n : known) if (!now.count(n)) evs.emplace_back(EvType::PortRemoved, n);
                known.swap(now);
                lk.lock();
                GMFunction cb = g_watch_cb;
                lk.unlock();
                for (auto& e : evs)
                {
                    gm_structs::AsioEvent ev{};
                    ev.type = e.first;
                    ev.name = e.second;
                    ev.address = e.second;
                    if (cb) cb.call(ev);
                }
                lk.lock();
            }
        }
    }

    std::int32_t serial_watch(GMFunction cb)
    {
        std::lock_guard<std::mutex> lk(g_watch_m);
        g_watch_cb = std::move(cb);
        if (!g_watch_thread.joinable())
        {
            g_watch_stop = false;
            // The first list is taken here, not on the thread: a port that shows up right after this call is then new
            g_watch_thread = std::thread(watch_loop, current_names());
        }
        return E(Err::Ok);
    }

    void serial_unwatch()
    {
        std::thread t;
        {
            std::lock_guard<std::mutex> lk(g_watch_m);
            g_watch_stop = true;
            g_watch_cb = nullptr;
            t.swap(g_watch_thread);
        }
        g_watch_cv.notify_all();
        if (t.joinable()) t.join();
    }
}

namespace ax
{
    // Our own virtual ports also show in asio_serial_list (type Virtual)
    void append_virtual_ports(std::vector<gm_structs::AsioSerialPortInfo>& out)
    {
        for (auto& n : virtual_port_names())
        {
            gm_structs::AsioSerialPortInfo p{};
            p.name = n;
            p.description = "Asio virtual serial port (" + n + ")";
            p.type = gm_enums::AsioPortType::Virtual;
            p.hardware_id = "asio:virtual";
            out.push_back(std::move(p));
        }
    }
}
