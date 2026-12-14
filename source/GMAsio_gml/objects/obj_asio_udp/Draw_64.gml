var _s = st;
asio_ui_panel(20, 20, 1240, 640, "UDP: LAN discovery on port " + string(ASIO_DEMO_UDP_PORT) + " (run this demo on two machines)");
asio_log_draw(_s.log, 32, 50);
if (_s.sock > 0)
{
    if (asio_ui_button(32, 600, 260, 44, "Send DISCOVER")) _s.discover();
    if (asio_ui_button(310, 600, 340, 44, _s.group ? "Leave " + ASIO_DEMO_GROUP : "Join multicast " + ASIO_DEMO_GROUP, _s.group))
    {
        var _r = _s.group ? asio_udp_leave_group(_s.sock, ASIO_DEMO_GROUP) : asio_udp_join_group(_s.sock, ASIO_DEMO_GROUP);
        if (_r == AsioError.Ok) _s.group = !_s.group; else asio_log_add(_s.log, asio_last_error(), ASIO_COL_ERR);
    }
}
