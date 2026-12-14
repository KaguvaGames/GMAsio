// TCP (client + listener), UDP, DNS and WebSockets (Boost.Beast: client + server).
#include "asio_stream.h"

#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/websocket.hpp>

#include <algorithm>
#include <set>

namespace ax
{
    using tcp = net::ip::tcp;
    using udp = net::ip::udp;
    namespace beast = boost::beast;
    namespace websocket = beast::websocket;
    namespace http = beast::http;

    SocketOpts to_opts(const std::optional<gm_structs::AsioSocketOptions>& o)
    {
        SocketOpts r;
        r.address = "0.0.0.0";
        if (!o) return r;
        if (o->address && !o->address->empty()) r.address = *o->address;
        r.reuse = o->reuse_address;
        r.broadcast = o->broadcast;
        r.no_delay = o->no_delay;
        r.max_message = o->max_message_size;
        return r;
    }

    namespace
    {
        std::string addr_of(const tcp::endpoint& ep)
        {
            auto a = ep.address();
            if (a.is_v6() && a.to_v6().is_v4_mapped()) a = net::ip::make_address_v4(net::ip::v4_mapped, a.to_v6());
            return a.to_string();
        }
        std::string addr_of(const udp::endpoint& ep)
        {
            auto a = ep.address();
            if (a.is_v6() && a.to_v6().is_v4_mapped()) a = net::ip::make_address_v4(net::ip::v4_mapped, a.to_v6());
            return a.to_string();
        }

        bool valid_port(int port, bool allow_zero) { return port >= (allow_zero ? 0 : 1) && port <= 65535; }
    }

    // -----------------------------------------------------------------------------------------------------------------
    // TCP connection (client or accepted)
    // -----------------------------------------------------------------------------------------------------------------
    class TcpHandle : public StreamHandle<tcp::socket>
    {
    public:
        explicit TcpHandle(GMFunction cb) : StreamHandle(Kind::TcpClient, std::move(cb), eng().io()) {}
        explicit TcpHandle(GMFunction cb, tcp::socket s) : StreamHandle(Kind::TcpClient, std::move(cb), std::move(s)) {}

        std::shared_ptr<tcp::resolver> resolver;

        void fill_endpoints()
        {
            boost::system::error_code ec;
            auto r = stream.remote_endpoint(ec);
            auto l = stream.local_endpoint(ec);
            std::lock_guard<std::mutex> lk(m);
            if (!ec) { remote_address = addr_of(r); remote_port = r.port(); local_port = l.port(); }
        }

    protected:
        void on_before_close() override
        {
            if (resolver) resolver->cancel();
            boost::system::error_code ec;
            stream.shutdown(tcp::socket::shutdown_both, ec);
        }
    };

    std::int32_t tcp_connect(const std::string& host, int port, GMFunction cb)
    {
        if (host.empty() || !valid_port(port, false)) return fail_create(cb, Err::InvalidArgument, "asio_tcp_connect: host must be set and port 1..65535");
        eng().ensure_running();
        auto h = std::make_shared<TcpHandle>(cb);
        h->name = host + ":" + std::to_string(port);
        h->remote_address = host;
        h->remote_port = port;
        eng().add(h);
        eng().post([h, host, port]()
        {
            h->resolver = std::make_shared<tcp::resolver>(eng().io());
            h->resolver->async_resolve(host, std::to_string(port), [h](const boost::system::error_code& ec, tcp::resolver::results_type res)
            {
                if (h->dead) return;
                if (ec)
                {
                    h->emit_simple(EvType::Error, map_error(ec, Err::NotFound), "cannot resolve " + h->name + ": " + ec.message());
                    return;
                }
                net::async_connect(h->stream, res, [h](const boost::system::error_code& ec2, const tcp::endpoint&)
                {
                    if (h->dead) return;
                    if (ec2)
                    {
                        h->emit_simple(EvType::Error, map_error(ec2, Err::OpenFailed), "cannot connect to " + h->name + ": " + ec2.message());
                        return;
                    }
                    boost::system::error_code e;
                    h->stream.set_option(tcp::no_delay(true), e);
                    h->fill_endpoints();
                    { std::lock_guard<std::mutex> lk(h->m); h->open = true; }
                    h->emit_simple(EvType::Connected);
                    h->start();
                });
            });
        });
        return h->id;
    }

    std::int32_t tcp_set_no_delay(const HandlePtr& hp, bool on)
    {
        if (!hp) { set_error("invalid handle"); return E(Err::InvalidHandle); }
        if (hp->kind != Kind::TcpClient) { set_error("not a TCP connection"); return E(Err::WrongType); }
        auto h = std::static_pointer_cast<TcpHandle>(hp);
        boost::system::error_code ec;
        eng().run_sync([&]() { h->stream.set_option(tcp::no_delay(on), ec); });
        if (ec) { set_error(ec.message()); return E(Err::NotConnected); }
        return E(Err::Ok);
    }

    // -----------------------------------------------------------------------------------------------------------------
    // WebSocket connection (client or accepted by a server)
    // -----------------------------------------------------------------------------------------------------------------
    class WsHandle : public Handle
    {
    public:
        WsHandle(GMFunction cb, tcp::socket s) : Handle(Kind::WsClient, std::move(cb)), ws(std::move(s)) { message_based = true; }
        explicit WsHandle(GMFunction cb) : Handle(Kind::WsClient, std::move(cb)), ws(eng().io()) { message_based = true; }

        websocket::stream<tcp::socket> ws;
        std::shared_ptr<tcp::resolver> resolver;
        beast::flat_buffer rbuf;
        std::deque<std::pair<OutBytes, bool>> txq;
        bool closing = false;
        bool closed = false;

        void start() override { read(); }

        void read()
        {
            auto self = std::static_pointer_cast<WsHandle>(shared_from_this());
            ws.async_read(rbuf, [self](const boost::system::error_code& ec, std::size_t)
            {
                if (ec)
                {
                    if (ec == net::error::operation_aborted || self->closed) return;
                    boost::system::error_code clean = ec == websocket::error::closed ? boost::system::error_code() : ec;
                    self->on_closed(clean);
                    self->close_now();
                    return;
                }
                Message msg;
                msg.data = beast::buffers_to_string(self->rbuf.data());
                msg.text = self->ws.got_text();
                self->rbuf.consume(self->rbuf.size());
                self->push_message(std::move(msg));
                self->read();
            });
        }

        void write(OutBytes data, bool text) override
        {
            if (closed || closing) return;
            txq.emplace_back(std::move(data), text);
            if (txq.size() == 1) write_next();
        }

        void write_next()
        {
            if (txq.empty())
            {
                if (closing) do_close();
                return;
            }
            auto self = std::static_pointer_cast<WsHandle>(shared_from_this());
            auto front = txq.front();
            ws.text(front.second);
            ws.async_write(net::buffer(*front.first), [self, front](const boost::system::error_code& ec, std::size_t n)
            {
                self->bytes_sent += n;
                self->send_queue -= (std::int64_t)front.first->size();
                if (!self->txq.empty()) self->txq.pop_front();
                if (ec)
                {
                    if (ec == net::error::operation_aborted || self->closed) return;
                    self->txq.clear();
                    self->send_queue = 0;
                    self->on_closed(ec);
                    self->close_now();
                    return;
                }
                self->write_next();
            });
        }

        void do_close()
        {
            if (closed) return;
            if (!ws.is_open()) { close_now(); return; }
            closed = true;
            auto self = std::static_pointer_cast<WsHandle>(shared_from_this());
            ws.async_close(websocket::close_code::normal, [self](const boost::system::error_code&)
            {
                boost::system::error_code e;
                self->ws.next_layer().close(e);
            });
        }

        void close_graceful() override
        {
            closing = true;
            if (txq.empty()) do_close();
        }

        void close_now() override
        {
            closed = true;
            if (resolver) resolver->cancel();
            boost::system::error_code e;
            ws.next_layer().close(e);
            txq.clear();
            send_queue = 0;
        }

        void fill_endpoints()
        {
            boost::system::error_code ec;
            auto r = ws.next_layer().remote_endpoint(ec);
            auto l = ws.next_layer().local_endpoint(ec);
            std::lock_guard<std::mutex> lk(m);
            if (!ec) { remote_address = addr_of(r); remote_port = r.port(); local_port = l.port(); }
        }
    };

    std::int32_t ws_connect(const std::string& url, GMFunction cb)
    {
        // ws://host[:port][/path]
        std::string rest;
        if (url.rfind("ws://", 0) == 0) rest = url.substr(5);
        else if (url.rfind("wss://", 0) == 0) return fail_create(cb, Err::Unsupported, "asio_ws_connect: wss:// (TLS) is not supported yet");
        else return fail_create(cb, Err::InvalidArgument, "asio_ws_connect: the URL must start with ws://");
        auto slash = rest.find('/');
        std::string hostport = rest.substr(0, slash);
        std::string path = slash == std::string::npos ? "/" : rest.substr(slash);
        std::string host = hostport;
        int port = 80;
        if (!hostport.empty() && hostport[0] == '[')
        {
            auto close = hostport.find(']');
            if (close == std::string::npos) return fail_create(cb, Err::InvalidArgument, "asio_ws_connect: bad IPv6 address");
            host = hostport.substr(1, close - 1);
            if (close + 1 < hostport.size() && hostport[close + 1] == ':') port = std::atoi(hostport.c_str() + close + 2);
        }
        else if (auto c = hostport.rfind(':'); c != std::string::npos)
        {
            host = hostport.substr(0, c);
            port = std::atoi(hostport.c_str() + c + 1);
        }
        if (host.empty() || !valid_port(port, false)) return fail_create(cb, Err::InvalidArgument, "asio_ws_connect: bad host or port in " + url);

        eng().ensure_running();
        auto h = std::make_shared<WsHandle>(cb);
        h->name = path;
        h->remote_address = host;
        h->remote_port = port;
        eng().add(h);
        const std::string host_header = hostport;
        eng().post([h, host, port, path, host_header]()
        {
            h->resolver = std::make_shared<tcp::resolver>(eng().io());
            h->resolver->async_resolve(host, std::to_string(port), [h, path, host_header](const boost::system::error_code& ec, tcp::resolver::results_type res)
            {
                if (h->dead || h->closed) return;
                if (ec) { h->emit_simple(EvType::Error, map_error(ec, Err::NotFound), "cannot resolve " + host_header + ": " + ec.message()); return; }
                net::async_connect(h->ws.next_layer(), res, [h, path, host_header](const boost::system::error_code& ec2, const tcp::endpoint&)
                {
                    if (h->dead || h->closed) return;
                    if (ec2) { h->emit_simple(EvType::Error, map_error(ec2, Err::OpenFailed), "cannot connect to " + host_header + ": " + ec2.message()); return; }
                    boost::system::error_code e;
                    h->ws.next_layer().set_option(tcp::no_delay(true), e);
                    h->ws.set_option(websocket::stream_base::timeout::suggested(beast::role_type::client));
                    h->ws.set_option(websocket::stream_base::decorator([](websocket::request_type& req)
                    {
                        req.set(http::field::user_agent, "GameMaker-Asio");
                    }));
                    h->ws.async_handshake(host_header, path, [h](const boost::system::error_code& ec3)
                    {
                        if (h->dead || h->closed) return;
                        if (ec3) { h->emit_simple(EvType::Error, Err::OpenFailed, "WebSocket handshake failed: " + ec3.message()); return; }
                        h->fill_endpoints();
                        { std::lock_guard<std::mutex> lk(h->m); h->open = true; }
                        h->emit_simple(EvType::Connected);
                        h->start();
                    });
                });
            });
        });
        return h->id;
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Listener: TCP or WebSocket server
    // -----------------------------------------------------------------------------------------------------------------
    class ListenerHandle : public Handle
    {
    public:
        ListenerHandle(Kind k, GMFunction cb) : Handle(k, std::move(cb)), acc(eng().io()) {}
        tcp::acceptor acc;
        SocketOpts opts;
        bool closed = false;

        void start() override { accept(); }

        void close_now() override
        {
            closed = true;
            boost::system::error_code ec;
            acc.close(ec);
        }

        void accept()
        {
            auto self = std::static_pointer_cast<ListenerHandle>(shared_from_this());
            acc.async_accept([self](const boost::system::error_code& ec, tcp::socket s)
            {
                if (self->closed || self->dead) return;
                if (ec)
                {
                    if (ec == net::error::operation_aborted) return;
                    // Out of descriptors etc.: try again a little later
                    auto t = std::make_shared<net::steady_timer>(eng().io(), std::chrono::milliseconds(100));
                    t->async_wait([self, t](const boost::system::error_code&) { if (!self->closed) self->accept(); });
                    return;
                }
                boost::system::error_code e;
                s.set_option(tcp::no_delay(self->opts.no_delay.value_or(true)), e);
                if (self->kind == Kind::TcpListener) self->on_tcp(std::move(s));
                else self->on_ws(std::move(s));
                self->accept();
            });
        }

        GMFunction cb_copy()
        {
            std::lock_guard<std::mutex> lk(m);
            return callback;
        }

        void announce(const HandlePtr& c, const std::string& path)
        {
            gm_structs::AsioEvent ev{};
            ev.type = EvType::Accepted;
            ev.peer = c->id;
            {
                std::lock_guard<std::mutex> lk(c->m);
                ev.address = c->remote_address;
                ev.port = c->remote_port;
            }
            ev.name = path;
            emit(std::move(ev));
        }

        void on_tcp(tcp::socket s)
        {
            auto c = std::make_shared<TcpHandle>(cb_copy(), std::move(s));
            c->parent = id;
            c->fill_endpoints();
            c->open = true;
            c->name = c->remote_address + ":" + std::to_string(c->remote_port);
            eng().add(c);
            announce(c, "");
            c->start();
        }

        void on_ws(tcp::socket s)
        {
            auto c = std::make_shared<WsHandle>(cb_copy(), std::move(s));
            c->parent = id;
            c->fill_endpoints();
            auto self = std::static_pointer_cast<ListenerHandle>(shared_from_this());
            auto buf = std::make_shared<beast::flat_buffer>();
            auto req = std::make_shared<http::request<http::string_body>>();
            http::async_read(c->ws.next_layer(), *buf, *req, [self, c, buf, req](const boost::system::error_code& ec, std::size_t)
            {
                if (ec || self->closed || self->dead || !websocket::is_upgrade(*req)) { c->close_now(); return; }
                c->ws.set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
                c->ws.set_option(websocket::stream_base::decorator([](websocket::response_type& res)
                {
                    res.set(http::field::server, "GameMaker-Asio");
                }));
                c->ws.read_message_max((std::size_t)self->opts.max_message.value_or(1 << 20));
                c->ws.async_accept(*req, [self, c, req](const boost::system::error_code& ec2)
                {
                    if (ec2 || self->closed || self->dead) { c->close_now(); return; }
                    std::string path(req->target());
                    c->name = path;
                    c->open = true;
                    eng().add(c);
                    self->announce(c, path);
                    c->start();
                });
            });
        }
    };

    namespace
    {
        std::int32_t listen_common(Kind kind, int port, const SocketOpts& o, GMFunction cb, const char* fn)
        {
            if (!valid_port(port, true)) return fail_create(cb, Err::InvalidArgument, std::string(fn) + ": port must be 0..65535");
            boost::system::error_code ec;
            auto addr = net::ip::make_address(o.address, ec);
            if (ec) return fail_create(cb, Err::InvalidArgument, std::string(fn) + ": bad address '" + o.address + "'");
            eng().ensure_running();
            auto h = std::make_shared<ListenerHandle>(kind, cb);
            h->opts = o;
            tcp::endpoint ep(addr, (unsigned short)port);
            h->acc.open(ep.protocol(), ec);
            if (!ec) h->acc.set_option(net::socket_base::reuse_address(o.reuse.value_or(true)), ec);
            if (!ec) h->acc.bind(ep, ec);
            if (!ec) h->acc.listen(net::socket_base::max_listen_connections, ec);
            if (ec)
            {
                boost::system::error_code e2;
                h->acc.close(e2);
                return fail_create(cb, map_error(ec, Err::OpenFailed), std::string(fn) + ": cannot listen on port " + std::to_string(port) + ": " + ec.message());
            }
            h->local_port = h->acc.local_endpoint(ec).port();
            h->name = o.address + ":" + std::to_string(h->local_port);
            h->open = true;
            eng().add(h);
            h->emit_simple(EvType::Connected);
            eng().post([h]() { h->start(); });
            return h->id;
        }
    }

    std::int32_t tcp_listen(int port, const SocketOpts& o, GMFunction cb) { return listen_common(Kind::TcpListener, port, o, std::move(cb), "asio_tcp_listen"); }
    std::int32_t ws_listen(int port, const SocketOpts& o, GMFunction cb) { return listen_common(Kind::WsServer, port, o, std::move(cb), "asio_ws_listen"); }

    // -----------------------------------------------------------------------------------------------------------------
    // UDP
    // -----------------------------------------------------------------------------------------------------------------
    class UdpHandle : public Handle
    {
    public:
        explicit UdpHandle(GMFunction cb) : Handle(Kind::Udp, std::move(cb)), sock(eng().io()) { message_based = true; }
        udp::socket sock;
        udp::endpoint from;
        std::array<char, 65536> buf{};
        bool closed = false;

        void start() override { recv(); }

        void recv()
        {
            auto self = std::static_pointer_cast<UdpHandle>(shared_from_this());
            sock.async_receive_from(net::buffer(buf), from, [self](const boost::system::error_code& ec, std::size_t n)
            {
                if (self->closed) return;
                if (ec)
                {
                    if (ec == net::error::operation_aborted) return;
                    // Windows reports ICMP "port unreachable" of an earlier send here: not fatal
                    if (ec != net::error::connection_refused && ec != net::error::connection_reset && ec != net::error::message_size)
                        self->emit_simple(EvType::Error, Err::IoFailed, "UDP receive: " + ec.message());
                    self->recv();
                    return;
                }
                Message msg;
                msg.data.assign(self->buf.data(), n);
                msg.address = addr_of(self->from);
                msg.port = self->from.port();
                self->push_message(std::move(msg));
                self->recv();
            });
        }

        void send_to(OutBytes data, const udp::endpoint& ep)
        {
            auto self = std::static_pointer_cast<UdpHandle>(shared_from_this());
            udp::endpoint target = ep;
            // An IPv4 target on an IPv6 socket: use the v4-mapped form
            if (sock.local_endpoint().protocol() == udp::v6() && target.address().is_v4())
                target = udp::endpoint(net::ip::make_address_v6(net::ip::v4_mapped, target.address().to_v4()), target.port());
            sock.async_send_to(net::buffer(*data), target, [self, data](const boost::system::error_code& ec, std::size_t n)
            {
                self->bytes_sent += n;
                self->send_queue -= (std::int64_t)data->size();
                if (ec && ec != net::error::operation_aborted && !self->closed)
                    self->emit_simple(EvType::Error, Err::IoFailed, "UDP send: " + ec.message());
            });
        }

        void close_now() override
        {
            closed = true;
            boost::system::error_code ec;
            sock.close(ec);
        }
    };

    std::int32_t udp_open(int port, const SocketOpts& o, GMFunction cb)
    {
        if (!valid_port(port, true)) return fail_create(cb, Err::InvalidArgument, "asio_udp_open: port must be 0..65535");
        boost::system::error_code ec;
        auto addr = net::ip::make_address(o.address, ec);
        if (ec) return fail_create(cb, Err::InvalidArgument, "asio_udp_open: bad address '" + o.address + "'");
        eng().ensure_running();
        auto h = std::make_shared<UdpHandle>(cb);
        udp::endpoint ep(addr, (unsigned short)port);
        h->sock.open(ep.protocol(), ec);
        if (!ec && o.reuse.value_or(false)) h->sock.set_option(net::socket_base::reuse_address(true), ec);
        if (!ec && o.broadcast.value_or(false)) h->sock.set_option(net::socket_base::broadcast(true), ec);
        if (!ec) h->sock.bind(ep, ec);
        if (ec)
        {
            boost::system::error_code e2;
            h->sock.close(e2);
            return fail_create(cb, map_error(ec, Err::OpenFailed), "asio_udp_open: cannot bind port " + std::to_string(port) + ": " + ec.message());
        }
        h->local_port = h->sock.local_endpoint(ec).port();
        h->name = o.address + ":" + std::to_string(h->local_port);
        h->open = true;
        eng().add(h);
        h->emit_simple(EvType::Connected);
        eng().post([h]() { h->start(); });
        return h->id;
    }

    std::int32_t udp_send(const HandlePtr& hp, const std::string& host, int port, OutBytes data)
    {
        if (!hp) { set_error("invalid handle"); return E(Err::InvalidHandle); }
        if (hp->kind != Kind::Udp) { set_error("not a UDP handle"); return E(Err::WrongType); }
        if (host.empty() || !valid_port(port, false)) { set_error("asio_udp_send: host must be set and port 1..65535"); return E(Err::InvalidArgument); }
        if (data->size() > 65507) { set_error("asio_udp_send: a datagram is at most 65507 bytes"); return E(Err::InvalidArgument); }
        auto h = std::static_pointer_cast<UdpHandle>(hp);
        const auto size = (std::int32_t)data->size();
        h->send_queue += size;
        eng().post([h, host, port, data]()
        {
            if (h->closed) return;
            boost::system::error_code ec;
            auto a = net::ip::make_address(host, ec);
            if (!ec) { h->send_to(data, udp::endpoint(a, (unsigned short)port)); return; }
            auto r = std::make_shared<udp::resolver>(eng().io());
            r->async_resolve(host, std::to_string(port), [h, r, data, host](const boost::system::error_code& e, udp::resolver::results_type res)
            {
                if (h->closed) return;
                if (e || res.empty())
                {
                    h->send_queue -= (std::int64_t)data->size();
                    h->emit_simple(EvType::Error, Err::NotFound, "UDP send: cannot resolve " + host);
                    return;
                }
                udp::endpoint pick = res.begin()->endpoint();
                for (auto& x : res) if (x.endpoint().address().is_v4()) { pick = x.endpoint(); break; }
                h->send_to(data, pick);
            });
        });
        return size;
    }

    std::int32_t udp_group(const HandlePtr& hp, const std::string& group, bool join)
    {
        if (!hp) { set_error("invalid handle"); return E(Err::InvalidHandle); }
        if (hp->kind != Kind::Udp) { set_error("not a UDP handle"); return E(Err::WrongType); }
        boost::system::error_code ec;
        auto a = net::ip::make_address(group, ec);
        if (ec || !a.is_multicast()) { set_error("'" + group + "' is not a multicast address"); return E(Err::InvalidArgument); }
        auto h = std::static_pointer_cast<UdpHandle>(hp);
        eng().run_sync([&]()
        {
            if (join) h->sock.set_option(net::ip::multicast::join_group(a), ec);
            else h->sock.set_option(net::ip::multicast::leave_group(a), ec);
        });
        if (ec) { set_error(std::string(join ? "join" : "leave") + " group " + group + ": " + ec.message()); return E(Err::IoFailed); }
        return E(Err::Ok);
    }

    std::int32_t udp_multicast_loop(const HandlePtr& hp, bool on)
    {
        if (!hp) { set_error("invalid handle"); return E(Err::InvalidHandle); }
        if (hp->kind != Kind::Udp) { set_error("not a UDP handle"); return E(Err::WrongType); }
        auto h = std::static_pointer_cast<UdpHandle>(hp);
        boost::system::error_code ec;
        eng().run_sync([&]() { h->sock.set_option(net::ip::multicast::enable_loopback(on), ec); });
        if (ec) { set_error(ec.message()); return E(Err::IoFailed); }
        return E(Err::Ok);
    }

    std::int32_t udp_multicast_ttl(const HandlePtr& hp, int ttl)
    {
        if (!hp) { set_error("invalid handle"); return E(Err::InvalidHandle); }
        if (hp->kind != Kind::Udp) { set_error("not a UDP handle"); return E(Err::WrongType); }
        if (ttl < 0 || ttl > 255) { set_error("ttl must be 0..255"); return E(Err::InvalidArgument); }
        auto h = std::static_pointer_cast<UdpHandle>(hp);
        boost::system::error_code ec;
        eng().run_sync([&]() { h->sock.set_option(net::ip::multicast::hops(ttl), ec); });
        if (ec) { set_error(ec.message()); return E(Err::IoFailed); }
        return E(Err::Ok);
    }

    // -----------------------------------------------------------------------------------------------------------------
    // DNS
    // -----------------------------------------------------------------------------------------------------------------
    std::int32_t resolve(const std::string& host, GMFunction cb)
    {
        auto fail = [&](Err e, const std::string& what)
        {
            set_error(what);
            gm_structs::AsioResolveResult r{};
            r.success = false;
            r.error = E(e);
            r.message = what;
            r.host = host;
            if (cb) cb.call(r);
            return E(e);
        };
        if (host.empty()) return fail(Err::InvalidArgument, "asio_resolve: empty host");
        if (!cb) return fail(Err::InvalidArgument, "asio_resolve: no callback");
        eng().ensure_running();
        eng().post([host, cb]()
        {
            auto r = std::make_shared<tcp::resolver>(eng().io());
            r->async_resolve(host, "", [r, host, cb](const boost::system::error_code& ec, tcp::resolver::results_type res)
            {
                gm_structs::AsioResolveResult out{};
                out.host = host;
                if (ec)
                {
                    out.success = false;
                    out.error = E(map_error(ec, Err::NotFound));
                    out.message = ec.message();
                }
                else
                {
                    std::vector<std::string> v4, v6;
                    std::set<std::string> seen;
                    for (auto& e : res)
                    {
                        std::string a = addr_of(e.endpoint());
                        if (!seen.insert(a).second) continue;
                        (e.endpoint().address().is_v4() ? v4 : v6).push_back(a);
                    }
                    out.addresses = v4;
                    out.addresses.insert(out.addresses.end(), v6.begin(), v6.end());
                    out.success = !out.addresses.empty();
                    out.error = out.success ? 0 : E(Err::NotFound);
                }
                cb.call(out);
            });
        });
        return E(Err::Ok);
    }
}
