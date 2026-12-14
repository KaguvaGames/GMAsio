// GMAsio demo: a small immediate-mode UI (Draw GUI only) shared by the demo rooms.

#macro ASIO_COL_PANEL   make_colour_rgb(36, 40, 50)
#macro ASIO_COL_BTN     make_colour_rgb(52, 58, 72)
#macro ASIO_COL_BTN_HOT make_colour_rgb(70, 80, 100)
#macro ASIO_COL_ACCENT  make_colour_rgb(255, 170, 60)
#macro ASIO_COL_TEXT    make_colour_rgb(230, 232, 238)
#macro ASIO_COL_DIM     make_colour_rgb(140, 146, 160)
#macro ASIO_COL_IN      make_colour_rgb(120, 210, 255)
#macro ASIO_COL_OUT     make_colour_rgb(150, 230, 140)
#macro ASIO_COL_ERR     make_colour_rgb(255, 110, 100)

function asio_ui_text(_x, _y, _text, _col = ASIO_COL_TEXT, _halign = fa_left)
{
    draw_set_halign(_halign);
    draw_set_valign(fa_top);
    draw_set_colour(_col);
    draw_text(_x, _y, _text);
    draw_set_halign(fa_left);
}

function asio_ui_panel(_x, _y, _w, _h, _title = "")
{
    draw_set_colour(ASIO_COL_PANEL);
    draw_set_alpha(0.92);
    draw_rectangle(_x, _y, _x + _w, _y + _h, false);
    draw_set_alpha(1);
    if (_title != "") asio_ui_text(_x + 10, _y + 6, _title, ASIO_COL_ACCENT);
}

/// A button; returns true on the frame it is clicked. `_on` draws it highlighted.
function asio_ui_button(_x, _y, _w, _h, _label, _on = false)
{
    var _mx = device_mouse_x_to_gui(0), _my = device_mouse_y_to_gui(0);
    var _hot = point_in_rectangle(_mx, _my, _x, _y, _x + _w, _y + _h);
    draw_set_colour(_on ? ASIO_COL_ACCENT : (_hot ? ASIO_COL_BTN_HOT : ASIO_COL_BTN));
    draw_roundrect_ext(_x, _y, _x + _w, _y + _h, 8, 8, false);
    asio_ui_text(_x + _w / 2, _y + (_h - string_height("A")) / 2, _label, _on ? c_black : ASIO_COL_TEXT, fa_center);
    return _hot && mouse_check_button_pressed(mb_left);
}

/// A scrolling log: an array of {text, col}; keeps the last `_max` lines
function asio_log_add(_log, _text, _col = ASIO_COL_TEXT, _max = 22)
{
    array_push(_log, { text: string(_text), col: _col });
    while (array_length(_log) > _max) array_delete(_log, 0, 1);
    show_debug_message("[GMAsio demo] " + string(_text));
}

function asio_log_draw(_log, _x, _y, _line_h = 22)
{
    for (var _i = 0; _i < array_length(_log); _i++) asio_ui_text(_x, _y + _i * _line_h, _log[_i].text, _log[_i].col);
}

/// A one-line text input fed by keyboard_string. Returns the text when Enter is pressed (and clears it), else undefined.
function asio_ui_input(_x, _y, _w, _label, _state)
{
    asio_ui_text(_x, _y, _label, ASIO_COL_DIM);
    draw_set_colour(ASIO_COL_BTN);
    draw_rectangle(_x, _y + 24, _x + _w, _y + 56, false);
    _state.text = keyboard_string;
    var _caret = (current_time div 500) mod 2 ? "_" : "";
    asio_ui_text(_x + 8, _y + 30, _state.text + _caret);
    if (keyboard_check_pressed(vk_enter))
    {
        var _t = _state.text;
        keyboard_string = "";
        _state.text = "";
        return _t;
    }
    return undefined;
}

/// Bytes as text for the logs: printable ASCII kept, the rest as \xNN
function asio_printable(_s)
{
    var _out = "";
    var _n = min(string_length(_s), 120);
    for (var _i = 1; _i <= _n; _i++)
    {
        var _c = string_char_at(_s, _i);
        var _o = ord(_c);
        if (_o == 10) _out += "\\n";
        else if (_o == 13) _out += "\\r";
        else if (_o < 32) _out += "\\x" + string_upper(asio_hex2(_o));
        else _out += _c;
    }
    if (string_length(_s) > _n) _out += "...";
    return _out;
}

function asio_hex2(_n)
{
    var _d = "0123456789abcdef";
    return string_char_at(_d, (_n div 16) + 1) + string_char_at(_d, (_n mod 16) + 1);
}

/// Name of an AsioEventType for the logs
function asio_event_name(_t)
{
    switch (_t)
    {
        case AsioEventType.Connected:   return "Connected";
        case AsioEventType.Data:        return "Data";
        case AsioEventType.Accepted:    return "Accepted";
        case AsioEventType.Closed:      return "Closed";
        case AsioEventType.Error:       return "Error";
        case AsioEventType.PortAdded:   return "PortAdded";
        case AsioEventType.PortRemoved: return "PortRemoved";
    }
    return "?" + string(_t);
}

function asio_port_type_name(_t)
{
    switch (_t)
    {
        case AsioPortType.Native:    return "native";
        case AsioPortType.Usb:       return "USB";
        case AsioPortType.Bluetooth: return "Bluetooth";
        case AsioPortType.Virtual:   return "virtual";
    }
    return "unknown";
}

/// "0x2341" style
function asio_hex4(_n)
{
    return "0x" + string_upper(asio_hex2(_n div 256) + asio_hex2(_n mod 256));
}
