#include "asio_engine.h"

#include <chrono>
#include <future>

namespace ax
{
    // -----------------------------------------------------------------------------------------------------------------
    // Last error
    // -----------------------------------------------------------------------------------------------------------------
    namespace
    {
        std::mutex g_err_m;
        std::string g_err;
    }

    void set_error(const std::string& what)
    {
        std::lock_guard<std::mutex> lk(g_err_m);
        g_err = what;
    }

    std::string last_error()
    {
        std::lock_guard<std::mutex> lk(g_err_m);
        return g_err;
    }

    Err map_error(const boost::system::error_code& ec, Err fallback)
    {
        namespace e = boost::asio::error;
        if (!ec) return Err::Ok;
        if (ec == boost::system::errc::no_such_file_or_directory || ec == e::host_not_found ||
            ec == e::host_not_found_try_again || ec == e::not_found
#ifdef _WIN32
            || ec.value() == 2 /* ERROR_FILE_NOT_FOUND */ || ec.value() == 3 /* ERROR_PATH_NOT_FOUND */
#endif
        )
            return Err::NotFound;
        if (ec == boost::system::errc::permission_denied || ec == boost::system::errc::device_or_resource_busy ||
            ec == e::access_denied || ec == e::address_in_use
#ifdef _WIN32
            || ec.value() == 5 /* ERROR_ACCESS_DENIED */
#endif
        )
            return Err::AccessDenied;
        if (ec == e::operation_not_supported) return Err::Unsupported;
        if (ec == e::not_connected) return Err::NotConnected;
        return fallback;
    }

    std::int32_t fail_create(const GMFunction& cb, Err err, const std::string& what)
    {
        set_error(what);
        if (cb)
        {
            gm_structs::AsioEvent ev{};
            ev.type = EvType::Error;
            ev.error = E(err);
            ev.message = what;
            cb.call(ev);
        }
        return E(err);
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Handle
    // -----------------------------------------------------------------------------------------------------------------
    void Handle::emit(gm_structs::AsioEvent ev)
    {
        if (dead) return;
        GMFunction cb;
        {
            std::lock_guard<std::mutex> lk(m);
            cb = callback;
        }
        ev.handle = id;
        if (cb) cb.call(ev);
    }

    void Handle::emit_simple(EvType t, Err err, const std::string& msg)
    {
        gm_structs::AsioEvent ev{};
        ev.type = t;
        ev.error = E(err);
        ev.message = msg;
        {
            std::lock_guard<std::mutex> lk(m);
            ev.address = remote_address;
            ev.port = remote_port;
            ev.name = name;
        }
        emit(std::move(ev));
    }

    void Handle::push_stream(const char* data, std::size_t n)
    {
        if (n == 0 || dead) return;
        bytes_received += n;
        bool send = false;
        int size = 0;
        {
            std::lock_guard<std::mutex> lk(m);
            rx.append(data, n);
            if (!data_notified)
            {
                data_notified = true;
                send = true;
                size = (int)rx.size();
            }
        }
        if (send)
        {
            gm_structs::AsioEvent ev{};
            ev.type = EvType::Data;
            ev.size = size;
            emit(std::move(ev));
        }
    }

    void Handle::push_message(Message msg)
    {
        if (dead) return;
        bytes_received += msg.data.size();
        bool send = false;
        int size = 0;
        {
            std::lock_guard<std::mutex> lk(m);
            messages.push_back(std::move(msg));
            if (!data_notified)
            {
                data_notified = true;
                send = true;
                size = (int)messages.size();
            }
        }
        if (send)
        {
            gm_structs::AsioEvent ev{};
            ev.type = EvType::Data;
            ev.size = size;
            emit(std::move(ev));
        }
    }

    void Handle::on_closed(const boost::system::error_code& ec)
    {
        {
            std::lock_guard<std::mutex> lk(m);
            if (!open) return; // already reported
            open = false;
        }
        if (dead) return;
        namespace e = boost::asio::error;
        const bool clean = !ec || ec == e::eof || ec == e::connection_reset || ec == e::broken_pipe;
        emit_simple(EvType::Closed, clean ? Err::Ok : map_error(ec, Err::IoFailed), ec ? ec.message() : std::string("closed"));
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Engine
    // -----------------------------------------------------------------------------------------------------------------
    Engine& Engine::get()
    {
        static Engine* e = new Engine(); // never destroyed: handlers may still hold references at process exit
        return *e;
    }

    void Engine::ensure_running()
    {
        std::lock_guard<std::mutex> lk(run_m_);
        if (running_) return;
        io_.restart();
        work_.emplace(net::make_work_guard(io_));
        std::promise<std::thread::id> started;
        auto fut = started.get_future();
        thread_ = std::thread([this, &started]()
        {
            started.set_value(std::this_thread::get_id());
            for (;;)
            {
                try
                {
                    io_.run();
                    break;
                }
                catch (const std::exception& ex)
                {
                    set_error(std::string("I/O thread: ") + ex.what());
                }
            }
        });
        io_thread_id_ = fut.get();
        running_ = true;
    }

    void Engine::shutdown()
    {
        std::lock_guard<std::mutex> lk(run_m_);
        std::vector<HandlePtr> hs;
        {
            std::lock_guard<std::mutex> hl(hm_);
            for (auto& kv : handles_) hs.push_back(kv.second);
            handles_.clear();
        }
        for (auto& h : hs) h->dead = true;
        if (!running_)
        {
            for (auto& h : hs)
            {
                std::lock_guard<std::mutex> hl(h->m);
                h->callback = nullptr;
            }
            return;
        }
        // Close everything on the I/O thread, then let run() drain the aborted handlers (max ~2 s)
        net::post(io_, [hs]() { for (auto& h : hs) { try { h->close_now(); } catch (...) {} } });
        work_.reset();
        auto t0 = std::chrono::steady_clock::now();
        while (!io_.stopped() && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(2))
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        io_.stop();
        if (thread_.joinable()) thread_.join();
        for (auto& h : hs)
        {
            std::lock_guard<std::mutex> hl(h->m);
            h->callback = nullptr;
        }
        io_thread_id_ = {};
        running_ = false;
    }

    std::int32_t Engine::add(const HandlePtr& h)
    {
        std::lock_guard<std::mutex> lk(hm_);
        h->id = next_id_++;
        if (next_id_ <= 0) next_id_ = 1;
        handles_[h->id] = h;
        return h->id;
    }

    HandlePtr Engine::find(std::int32_t id)
    {
        std::lock_guard<std::mutex> lk(hm_);
        auto it = handles_.find(id);
        return it == handles_.end() ? nullptr : it->second;
    }

    HandlePtr Engine::take(std::int32_t id)
    {
        std::lock_guard<std::mutex> lk(hm_);
        auto it = handles_.find(id);
        if (it == handles_.end()) return nullptr;
        HandlePtr h = it->second;
        handles_.erase(it);
        return h;
    }

    std::vector<HandlePtr> Engine::children(std::int32_t parent)
    {
        std::vector<HandlePtr> out;
        std::lock_guard<std::mutex> lk(hm_);
        for (auto& kv : handles_)
            if (kv.second->parent == parent) out.push_back(kv.second);
        return out;
    }

    std::vector<HandlePtr> Engine::all()
    {
        std::vector<HandlePtr> out;
        std::lock_guard<std::mutex> lk(hm_);
        for (auto& kv : handles_) out.push_back(kv.second);
        return out;
    }

    bool Engine::run_sync(const std::function<void()>& fn)
    {
        ensure_running();
        if (on_io_thread())
        {
            fn();
            return true;
        }
        auto p = std::make_shared<std::promise<void>>();
        auto f = p->get_future();
        net::post(io_, [fn, p]()
        {
            try { fn(); } catch (...) {}
            p->set_value();
        });
        return f.wait_for(std::chrono::seconds(5)) == std::future_status::ready;
    }

    void Engine::post(std::function<void()> fn)
    {
        ensure_running();
        net::post(io_, [fn = std::move(fn)]()
        {
            try { fn(); } catch (const std::exception& ex) { set_error(ex.what()); }
        });
    }
}
