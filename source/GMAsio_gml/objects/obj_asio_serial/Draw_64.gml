var _s = st;
// Ports
asio_ui_panel(20, 20, 560, 640, "Serial ports (click one)");
for (var _i = 0; _i < array_length(_s.ports); _i++)
{
    var _p = _s.ports[_i], _y = 50 + _i * 56;
    if (_y > 470) break;
    var _label = _p.name + "   [" + asio_port_type_name(_p.type) + (_p.vid != 0 ? " " + asio_hex4(_p.vid) + ":" + asio_hex4(_p.pid) : "") + "]";
    if (asio_ui_button(30, _y, 540, 48, "", _s.sel == _i)) _s.sel = _i;
    asio_ui_text(42, _y + 4, _label, _s.sel == _i ? c_black : ASIO_COL_TEXT);
    asio_ui_text(42, _y + 24, string_copy(_p.description + (_p.serial_number != "" ? "  s/n " + _p.serial_number : ""), 1, 64), _s.sel == _i ? c_black : ASIO_COL_DIM);
}
if (array_length(_s.ports) == 0) asio_ui_text(30, 60, _s.web ? "No ports yet: click Pick port and choose your device." : "No serial ports. Plug one in (hot-plug updates this list).", ASIO_COL_DIM);

var _y0 = 490;
if (asio_ui_button(30, _y0, 100, 40, "9600", _s.baud == 9600)) _s.baud = 9600;
if (asio_ui_button(140, _y0, 100, 40, "115200", _s.baud == 115200)) _s.baud = 115200;
var _open = _s.port > 0 && asio_is_valid(_s.port);
if (!_open && asio_ui_button(250, _y0, 150, 40, "Open") && array_length(_s.ports) > 0) _s.open(_s.ports[_s.sel].name);
if (_open && asio_ui_button(250, _y0, 150, 40, "Close")) { asio_close(_s.port); _s.port = -1; asio_log_add(_s.log, "closed", ASIO_COL_DIM); }
if (_s.web)
{
    // Called from the click itself: browsers show the chooser only right after a user gesture
    if (asio_ui_button(410, _y0, 160, 40, "Pick port")) asio_serial_request(0, 0, _s.on_request);
}
else if (asio_ui_button(410, _y0, 160, 40, "Refresh")) _s.ports = asio_serial_list();
if (_open)
{
    if (asio_ui_button(30, _y0 + 50, 100, 40, "DTR", _s.dtr)) { _s.dtr = !_s.dtr; asio_serial_set_dtr(_s.port, _s.dtr); }
    if (asio_ui_button(140, _y0 + 50, 100, 40, "RTS", _s.rts)) { _s.rts = !_s.rts; asio_serial_set_rts(_s.port, _s.rts); }
    if (asio_ui_button(250, _y0 + 50, 150, 40, "Break")) asio_serial_send_break(_s.port, 250);
    var _sig = asio_serial_get_signals(_s.port);
    asio_ui_text(30, _y0 + 100, is_undefined(_sig) ? "no modem lines" :
        "CTS " + string(_sig.cts) + "  DSR " + string(_sig.dsr) + "  RI " + string(_sig.ri) + "  CD " + string(_sig.cd), ASIO_COL_DIM);
}
if ((_s.web || os_type != os_windows) && _s.device <= 0 && asio_ui_button(410, _y0 + 50, 160, 40, "Virtual device")) _s.make_device();

// Terminal
asio_ui_panel(600, 20, 660, 640, "Terminal");
asio_log_draw(_s.log, 612, 50);
var _line = asio_ui_input(612, 580, 636, "Type and press Enter (a line feed is added)", _s.input);
if (!is_undefined(_line))
{
    if (_open) { asio_write_string(_s.port, _line + "\n"); asio_log_add(_s.log, "> " + _line, ASIO_COL_OUT); }
    else asio_log_add(_s.log, "open a port first", ASIO_COL_ERR);
}
