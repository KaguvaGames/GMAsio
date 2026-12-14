/// TCP demo: an echo server (any interface, a free port) and a client that connects to it.
/// Other programs can connect too: telnet / nc <this machine> <port>.
st = { log: [], server: -1, client: -1, port: 0, input: { text: "" } };

st.on_server = method(st, function(_ev)
{
    switch (_ev.type)
    {
        case AsioEventType.Accepted: asio_log_add(log, "server: connection from " + _ev.address + ":" + string(_ev.port) + " (handle " + string(_ev.peer) + ")", ASIO_COL_ACCENT); break;
        case AsioEventType.Data:
            // a connection of the server: echo every whole line back in capitals
            while (asio_has_line(_ev.handle, "\n"))
            {
                var _l = asio_read_line(_ev.handle, "\n");
                asio_log_add(log, "server got: " + asio_printable(_l), ASIO_COL_IN);
                asio_write_string(_ev.handle, "ECHO " + string_upper(_l) + "\n");
            }
            break;
        case AsioEventType.Closed: asio_log_add(log, "server: " + string(_ev.handle) + " left", ASIO_COL_DIM); asio_close(_ev.handle); break;
        case AsioEventType.Error:  asio_log_add(log, "server error: " + _ev.message, ASIO_COL_ERR); break;
    }
});

st.on_client = method(st, function(_ev)
{
    switch (_ev.type)
    {
        case AsioEventType.Connected:
            asio_log_add(log, "client: connected to " + _ev.address + ":" + string(_ev.port), ASIO_COL_ACCENT);
            asio_write_string(_ev.handle, "hello from GameMaker\n");
            break;
        case AsioEventType.Data: while (asio_has_line(_ev.handle, "\n")) asio_log_add(log, "client got: " + asio_read_line(_ev.handle, "\n"), ASIO_COL_OUT); break;
        case AsioEventType.Closed: asio_log_add(log, "client: closed", ASIO_COL_DIM); break;
        case AsioEventType.Error:  asio_log_add(log, "client error: " + _ev.message, ASIO_COL_ERR); global.asio_msg = _ev.message; break;
    }
});

st.server = asio_tcp_listen(0, undefined, st.on_server);
if (st.server > 0)
{
    st.port = asio_get_info(st.server).local_port;
    asio_log_add(st.log, "echo server listening on port " + string(st.port), ASIO_COL_ACCENT);
    st.client = asio_tcp_connect("127.0.0.1", st.port, st.on_client);
}
else global.asio_msg = asio_last_error();
keyboard_string = "";
