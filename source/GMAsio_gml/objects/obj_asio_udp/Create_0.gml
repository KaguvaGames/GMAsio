/// UDP demo: LAN discovery. Every copy of this demo on the network answers DISCOVER with HERE.
/// One socket on port 47777 (shared: reuse_address), broadcast allowed, plus a multicast group.
#macro ASIO_DEMO_UDP_PORT 47777
#macro ASIO_DEMO_GROUP "239.255.77.1"
st = { log: [], sock: -1, group: false, sent: 0 };
global.asio_demo_tag = global[$ "asio_demo_tag"] ?? irandom_range(1000, 9999);

st.on_udp = method(st, function(_ev)
{
    if (_ev.type == AsioEventType.Error) { asio_log_add(log, "error: " + _ev.message, ASIO_COL_ERR); return; }
    if (_ev.type != AsioEventType.Data) return;
    repeat (asio_available(_ev.handle))
    {
        var _msg = asio_read_string(_ev.handle);
        var _from = asio_udp_last_sender(_ev.handle);
        asio_log_add(log, _from.address + ":" + string(_from.port) + "  " + asio_printable(_msg), ASIO_COL_IN);
        if (_msg == "DISCOVER") asio_udp_send_string(_ev.handle, _from.address, _from.port, "HERE " + (os_type == os_windows ? "Windows" : (os_type == os_macosx ? "macOS" : "Linux")) + " #" + string(global.asio_demo_tag));
    }
});

st.discover = method(st, function()
{
    asio_udp_send_string(sock, "255.255.255.255", ASIO_DEMO_UDP_PORT, "DISCOVER");
    asio_udp_send_string(sock, "127.0.0.1", ASIO_DEMO_UDP_PORT, "DISCOVER");
    if (group) asio_udp_send_string(sock, ASIO_DEMO_GROUP, ASIO_DEMO_UDP_PORT, "DISCOVER");
    asio_log_add(log, "sent DISCOVER (broadcast" + (group ? ", multicast" : "") + ", this machine)", ASIO_COL_OUT);
});

var _o = new AsioSocketOptions();
_o.address = "0.0.0.0";
_o.reuse_address = true;
_o.broadcast = true;
st.sock = asio_udp_open(ASIO_DEMO_UDP_PORT, _o, st.on_udp);
if (st.sock < 0) st.sock = asio_udp_open(0, _o, st.on_udp); // the port is taken by another program
if (st.sock > 0)
{
    asio_log_add(st.log, "UDP socket on port " + string(asio_get_info(st.sock).local_port), ASIO_COL_ACCENT);
    st.discover();
}
else global.asio_msg = asio_last_error();
