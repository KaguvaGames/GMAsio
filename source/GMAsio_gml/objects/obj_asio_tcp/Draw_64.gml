var _s = st;
asio_ui_panel(20, 20, 1240, 640, "TCP: echo server on port " + string(_s.port) + "   (also try: telnet 127.0.0.1 " + string(_s.port) + ")");
asio_log_draw(_s.log, 32, 50);
if (_s.server > 0)
{
    var _i = asio_get_info(_s.server);
    asio_ui_text(1240, 50, "connections: " + string(_i.connections), ASIO_COL_DIM, fa_right);
}
if (_s.client > 0 && asio_is_valid(_s.client))
{
    var _c = asio_get_info(_s.client);
    asio_ui_text(1240, 74, "client sent " + string(_c.bytes_sent) + " B, got " + string(_c.bytes_received) + " B", ASIO_COL_DIM, fa_right);
}
var _line = asio_ui_input(32, 580, 1000, "Type and press Enter: the client sends it, the server echoes it", _s.input);
if (!is_undefined(_line) && _s.client > 0) { asio_write_string(_s.client, _line + "\n"); asio_log_add(_s.log, "client sent: " + _line, ASIO_COL_TEXT); }
if (asio_ui_button(1060, 600, 190, 40, "Reconnect"))
{
    if (asio_is_valid(_s.client)) asio_close(_s.client);
    _s.client = asio_tcp_connect("127.0.0.1", _s.port, _s.on_client);
}
