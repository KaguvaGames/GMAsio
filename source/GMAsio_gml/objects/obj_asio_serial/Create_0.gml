/// Serial demo: the port list (with USB VID/PID), hot-plug, open / close, a terminal, DTR / RTS, and a virtual device.
/// Callbacks are bound to a struct (st), not to this instance: an event already queued when the room ends is harmless.
st = {
    log: [], ports: [], sel: 0, port: -1, device: -1, baud: 115200, dtr: false, rts: false, input: { text: "" }
};

// Events of the port we open
st.on_port = method(st, function(_ev)
{
    switch (_ev.type)
    {
        case AsioEventType.Connected: asio_log_add(log, "open: " + _ev.name, ASIO_COL_ACCENT); break;
        case AsioEventType.Data:      asio_log_add(log, "< " + asio_printable(asio_read_string(_ev.handle)), ASIO_COL_IN); break;
        case AsioEventType.Closed:    asio_log_add(log, "closed (unplugged?) " + _ev.message, ASIO_COL_ERR); break;
        case AsioEventType.Error:     asio_log_add(log, "error: " + _ev.message, ASIO_COL_ERR); global.asio_msg = _ev.message; break;
    }
});

// Hot-plug
st.on_watch = method(st, function(_ev)
{
    asio_log_add(log, (_ev.type == AsioEventType.PortAdded ? "+ port " : "- port ") + _ev.name, ASIO_COL_ACCENT);
    ports = asio_serial_list();
});

// The virtual device: answers every line it gets, like a small instrument would
st.on_device = method(st, function(_ev)
{
    if (_ev.type != AsioEventType.Data) return;
    while (asio_has_line(_ev.handle, "\n"))
    {
        var _line = asio_read_line(_ev.handle, "\n");
        asio_write_string(_ev.handle, "DEVICE> " + string_upper(_line) + "\n");
    }
});

st.open = method(st, function(_name)
{
    if (port > 0) asio_close(port);
    var _set = new AsioSerialSettings();
    _set.baud_rate = baud;
    port = asio_serial_open(_name, _set, on_port);
    if (port < 0) { asio_log_add(log, "cannot open " + _name + ": " + asio_last_error(), ASIO_COL_ERR); global.asio_msg = asio_last_error(); }
});

// HTML5: the browser's port chooser. It must open within a few seconds of a click, so the button calls it.
st.on_request = method(st, function(_ev)
{
    if (_ev.type == AsioEventType.PortAdded)
    {
        asio_log_add(log, "granted " + _ev.name + " (it stays in the list on this site)", ASIO_COL_ACCENT);
        ports = asio_serial_list();
        for (var _i = 0; _i < array_length(ports); _i++) if (ports[_i].name == _ev.name) sel = _i;
    }
    else { asio_log_add(log, "no port: " + _ev.message, ASIO_COL_ERR); global.asio_msg = _ev.message; }
});

st.make_device = method(st, function()
{
    if (device > 0) return;
    device = asio_serial_create_virtual(on_device);
    if (device < 0) { asio_log_add(log, "virtual port: " + asio_last_error(), ASIO_COL_ERR); return; }
    asio_log_add(log, "virtual device at " + asio_get_info(device).name + " (open it here, or from any serial program)", ASIO_COL_ACCENT);
});

st.ports = asio_serial_list();
asio_serial_watch(st.on_watch);
keyboard_string = "";
asio_log_add(st.log, string(array_length(st.ports)) + " serial port(s)", ASIO_COL_DIM);

st.web = os_browser != browser_not_a_browser;
if (st.web) asio_log_add(st.log, "Browser: Pick port asks for a device (Chrome / Edge / Opera)", ASIO_COL_DIM);

// The autotest's screenshot: a virtual device, opened and talked to (macOS / Linux / browser)
if (global.asio_autotest_active && (st.web || os_type != os_windows))
{
    st.make_device();
    if (st.device > 0)
    {
        st.open(asio_get_info(st.device).name);
        asio_write_string(st.port, "hello device\n");
    }
}
