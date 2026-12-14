/// WebSocket demo: a server on port 8765 that relays every message to everyone, and a client connected to it.
/// A browser can join: open its console and run
///   ws = new WebSocket("ws://localhost:8765/browser"); ws.onmessage = e => console.log(e.data); ws.send("hi")
st = { log: [], server: -1, client: -1, port: 0, input: { text: "" } };

st.on_server = method(st, function(_ev)
{
    switch (_ev.type)
    {
        case AsioEventType.Accepted:
            asio_log_add(log, "server: " + _ev.address + " joined " + _ev.name + " (handle " + string(_ev.peer) + ")", ASIO_COL_ACCENT);
            asio_write_string(_ev.peer, "welcome, you are #" + string(_ev.peer));
            break;
        case AsioEventType.Data:
            repeat (asio_available(_ev.handle))
            {
                var _m = asio_read_string(_ev.handle);
                var _txt = asio_ws_last_was_text(_ev.handle);
                asio_log_add(log, "server got from #" + string(_ev.handle) + ": " + (_txt ? _m : "<" + string(string_byte_length(_m)) + " binary bytes>"), ASIO_COL_IN);
                asio_broadcast_string(server, "#" + string(_ev.handle) + " says: " + _m);
            }
            break;
        case AsioEventType.Closed: asio_log_add(log, "server: #" + string(_ev.handle) + " left", ASIO_COL_DIM); asio_close(_ev.handle); break;
        case AsioEventType.Error:  asio_log_add(log, "server error: " + _ev.message, ASIO_COL_ERR); break;
    }
});

st.on_client = method(st, function(_ev)
{
    switch (_ev.type)
    {
        case AsioEventType.Connected: asio_log_add(log, "client: connected", ASIO_COL_ACCENT); asio_write_string(_ev.handle, "hello from GameMaker"); break;
        case AsioEventType.Data:      repeat (asio_available(_ev.handle)) asio_log_add(log, "client got: " + asio_read_string(_ev.handle), ASIO_COL_OUT); break;
        case AsioEventType.Closed:    asio_log_add(log, "client: closed " + _ev.message, ASIO_COL_DIM); break;
        case AsioEventType.Error:     asio_log_add(log, "client error: " + _ev.message, ASIO_COL_ERR); global.asio_msg = _ev.message; break;
    }
});

st.server = asio_ws_listen(8765, undefined, st.on_server);
if (st.server < 0) st.server = asio_ws_listen(0, undefined, st.on_server); // 8765 is taken
if (st.server > 0)
{
    st.port = asio_get_info(st.server).local_port;
    asio_log_add(st.log, "WebSocket server on ws://<this machine>:" + string(st.port) + "/", ASIO_COL_ACCENT);
    st.client = asio_ws_connect("ws://127.0.0.1:" + string(st.port) + "/demo", st.on_client);
}
else global.asio_msg = asio_last_error();
keyboard_string = "";
