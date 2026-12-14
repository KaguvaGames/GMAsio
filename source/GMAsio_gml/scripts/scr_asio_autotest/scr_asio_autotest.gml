// GMAsio unattended autotest (GMASIO_AUTOTEST=1 or the command-line argument -asio_autotest).
// Runs loopback checks of every feature (virtual serial pair, TCP, UDP, multicast, DNS, WebSocket, errors, restart),
// then visits every demo room, saves a screenshot of each and quits.
// Output: <save folder>/gmasio_autotest_log.txt ("PASS"/"FAIL"/"WARN"/"SKIP" lines, "done pass=N fail=M" last) + gmasio_autotest_*.png

function at_log(_line)
{
    show_debug_message("[GMAsio autotest] " + _line);
    var _f = file_text_open_append(game_save_id + "gmasio_autotest_log.txt");
    file_text_write_string(_f, _line);
    file_text_writeln(_f);
    file_text_close(_f);
}

function at_check(_name, _ok, _detail = "")
{
    if (_ok) global.at.pass++; else global.at.fail++;
    at_log((_ok ? "PASS " : "FAIL ") + _name + (_detail != "" ? "  (" + string(_detail) + ")" : "") + (_ok ? "" : "  last_error='" + asio_last_error() + "'"));
}

function at_warn(_name, _ok, _detail = "")
{
    if (!_ok) global.at.warn++;
    at_log((_ok ? "PASS " : "WARN ") + _name + (_detail != "" ? "  (" + string(_detail) + ")" : ""));
}

/// The callback every test handle uses: events are kept in order
function at_cb(_ev)
{
    array_push(global.at.events, _ev);
}

function at_count(_type, _handle)
{
    var _n = 0;
    var _e = global.at.events;
    for (var _i = 0; _i < array_length(_e); _i++) if (_e[_i].type == _type && _e[_i].handle == _handle) _n++;
    return _n;
}

function at_find(_type, _handle)
{
    var _e = global.at.events;
    for (var _i = 0; _i < array_length(_e); _i++) if (_e[_i].type == _type && _e[_i].handle == _handle) return _e[_i];
    return undefined;
}

function at_find_name(_type, _name)
{
    var _e = global.at.events;
    for (var _i = 0; _i < array_length(_e); _i++) if (_e[_i].type == _type && _e[_i].name == _name) return _e[_i];
    return undefined;
}

/// A buffer of `_size` bytes holding a test pattern
function at_pattern(_size, _mul)
{
    var _b = buffer_create(_size, buffer_fixed, 1);
    for (var _i = 0; _i < _size; _i++) buffer_poke(_b, _i, buffer_u8, (_i * _mul + 3) mod 251);
    return _b;
}

function at_pattern_ok(_b, _size, _mul)
{
    for (var _i = 0; _i < _size; _i++) if (buffer_peek(_b, _i, buffer_u8) != (_i * _mul + 3) mod 251) return false;
    return true;
}

/// True in a browser (HTML5): GMAsio.js instead of the native library. os_type is not reliable there.
function at_web()
{
    return os_browser != browser_not_a_browser;
}

function at_local_opts()
{
    var _o = new AsioSocketOptions();
    _o.address = "127.0.0.1";
    return _o;
}

function asio_autotest_begin()
{
    if (file_exists(game_save_id + "gmasio_autotest_log.txt")) file_delete(game_save_id + "gmasio_autotest_log.txt");
    global.at = {
        pass: 0, fail: 0, warn: 0,
        events: [],
        tests: asio_autotest_tests(),
        index: -1, t: 0, cur: undefined,
        rooms: [rm_asio_serial, rm_asio_tcp, rm_asio_udp, rm_asio_ws, rm_asio_dns],
        room_index: -1, room_t: 0,
        phase: "tests",
        start_time: current_time
    };
    var _os = at_web() ? "html5" : (os_type == os_windows ? "windows" : (os_type == os_macosx ? "macos" : (os_type == os_linux ? "linux" : string(os_type))));
    at_log("GMAsio autotest on " + _os + ": " + asio_get_version());
}

function asio_autotest_step()
{
    var _a = global.at;
    if (_a.phase == "tests")
    {
        if (is_undefined(_a.cur))
        {
            _a.index++;
            if (_a.index >= array_length(_a.tests)) { _a.phase = "rooms"; return; }
            _a.cur = _a.tests[_a.index];
            _a.t = 0;
            at_log("-- " + _a.cur.name);
            _a.cur.start();
            return;
        }
        _a.t++;
        var _done = _a.cur.update(_a.t);
        if (!_done && _a.t > _a.cur.timeout)
        {
            at_check(_a.cur.name + ": finished in time", false, "stuck at stage " + string(_a.cur.stage));
            _done = true;
        }
        if (_done)
        {
            _a.cur.cleanup();
            _a.cur = undefined;
        }
        return;
    }
    if (_a.phase == "rooms")
    {
        if (--_a.room_t > 0) return;
        if (_a.room_index >= 0)
        {
            var _name = room_get_name(room);
            if (!at_web()) screen_save(game_save_id + "gmasio_autotest_" + _name + ".png");
            at_log("screenshot " + _name + " last_message='" + global.asio_msg + "'");
        }
        _a.room_index++;
        if (_a.room_index < array_length(_a.rooms))
        {
            room_goto(_a.rooms[_a.room_index]);
            _a.room_t = 150;
            return;
        }
        at_log("done pass=" + string(_a.pass) + " fail=" + string(_a.fail) + " warn=" + string(_a.warn) + " seconds=" + string((current_time - _a.start_time) / 1000));
        game_end();
    }
}

/// The text with every other byte than printable ASCII as <code>, to see line noise in the log
function at_visible(_text)
{
    var _out = "";
    for (var _i = 1; _i <= min(string_length(_text), 200); _i++)
    {
        var _c = string_char_at(_text, _i), _o = ord(_c);
        _out += (_o >= 32 && _o < 127) ? _c : "<" + string(_o) + ">";
    }
    return "'" + _out + "'";
}

/// The tests, in order. Each: start() once, update(frames) until it returns true (or `timeout` frames), cleanup().
function asio_autotest_tests()
{
    var _tests = [];

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "library", timeout: 10, stage: 0,
        start: function()
        {
            var _v = asio_get_version();
            at_check("asio_get_version", string_pos("GMAsio", _v) == 1 && string_pos(at_web() ? "HTML5" : "Boost", _v) > 0, _v);
            at_check("asio_get_type(invalid) == None", asio_get_type(987654) == AsioHandleType.None);
            at_check("asio_is_valid(invalid) == false", !asio_is_valid(987654));
            at_check("asio_close(invalid) == InvalidHandle", asio_close(987654) == AsioError.InvalidHandle);
            at_check("asio_write_string(invalid) == InvalidHandle", asio_write_string(987654, "x") == AsioError.InvalidHandle);
            at_check("asio_get_info(invalid).type == None", asio_get_info(987654).type == AsioHandleType.None);
        },
        update: function(_t) { return true; },
        cleanup: function() {}
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "serial: list", timeout: 10, stage: 0,
        start: function()
        {
            var _ports = asio_serial_list();
            at_check("asio_serial_list returns an array", is_array(_ports), string(array_length(_ports)) + " port(s)");
            for (var _i = 0; _i < array_length(_ports); _i++)
            {
                var _p = _ports[_i];
                at_log("  port " + _p.name + " [" + asio_port_type_name(_p.type) + "] vid=" + asio_hex4(_p.vid) + " pid=" + asio_hex4(_p.pid)
                    + " serial='" + _p.serial_number + "' mfg='" + _p.manufacturer + "' product='" + _p.product + "' desc='" + _p.description + "'");
            }
        },
        update: function(_t) { return true; },
        cleanup: function() {}
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "serial: open a missing port", timeout: 60, stage: 0, port: "", before: 0,
        start: function()
        {
            port = at_web() ? "web:999" : (os_type == os_windows ? "COM250" : "/dev/asio_no_such_port");
            before = at_count(AsioEventType.Error, 0);
            var _r = asio_serial_open(port, undefined, at_cb);
            at_check("asio_serial_open(missing) < 0", _r < 0, "returned " + string(_r));
            at_check("error is NotFound / OpenFailed", _r == AsioError.NotFound || _r == AsioError.OpenFailed, asio_last_error());
        },
        update: function(_t)
        {
            if (_t < 20) return false; // give a duplicate the chance to show up
            at_check("callback got exactly one Error", at_count(AsioEventType.Error, 0) - before == 1);
            return true;
        },
        cleanup: function() {}
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "serial: virtual port loopback (pty)", timeout: 600, stage: 0, v: -1, s: -1, vname: "", rb: -1, wb: -1,
        start: function()
        {
            asio_serial_watch(at_cb);
            v = asio_serial_create_virtual(at_cb);
            if (os_type == os_windows && !at_web())
            {
                at_check("asio_serial_create_virtual on Windows == Unsupported", v == AsioError.Unsupported, string(v));
                stage = 99;
                return;
            }
            at_check("asio_serial_create_virtual > 0", v > 0, string(v));
            if (v <= 0) { stage = 99; return; }
            vname = asio_get_info(v).name;
            at_check("virtual port has a device path", string_pos(at_web() ? "virtual:" : "/dev/", vname) == 1, vname);
            at_check("asio_get_type == VirtualSerial", asio_get_type(v) == AsioHandleType.VirtualSerial);
            var _ports = asio_serial_list(), _seen = false;
            for (var _i = 0; _i < array_length(_ports); _i++) if (_ports[_i].name == vname && _ports[_i].type == AsioPortType.Virtual) _seen = true;
            at_check("asio_serial_list shows the virtual port", _seen);
            stage = 1;
        },
        update: function(_t)
        {
            switch (stage)
            {
                case 99: return true;
                case 1: // hot-plug sees it (the watcher polls twice a second)
                    if (is_undefined(at_find_name(AsioEventType.PortAdded, vname))) return false;
                    at_check("hot-plug: PortAdded " + vname, true);
                    var _set = new AsioSerialSettings();
                    _set.baud_rate = 115200;
                    _set.data_bits = 8;
                    _set.parity = AsioParity.None;
                    _set.stop_bits = AsioStopBits.One;
                    _set.flow_control = AsioFlowControl.None;
                    s = asio_serial_open(vname, _set, at_cb);
                    at_check("asio_serial_open(virtual) > 0", s > 0, string(s));
                    if (s <= 0) return true;
                    stage = 2;
                    return false;
                case 2:
                    if (at_count(AsioEventType.Connected, s) == 0) return false;
                    at_check("serial Connected event", true);
                    at_check("asio_write_string (program -> device)", asio_write_string(s, "ping\r\nsecond\n") == 13);
                    stage = 3;
                    return false;
                case 3:
                    if (!asio_has_line(v, "\n")) return false;
                    at_check("device got a Data event", at_count(AsioEventType.Data, v) >= 1);
                    at_check("asio_read_line(\\r\\n) == ping", asio_read_line(v, "\r\n") == "ping");
                    if (!asio_has_line(v, "\n")) return false;
                    at_check("asio_read_line(\\n) == second", asio_read_line(v, "\n") == "second");
                    at_check("device queue empty", asio_available(v) == 0);
                    wb = at_pattern(300, 7);
                    at_check("asio_write 300 binary bytes (device -> program)", asio_write(v, wb, 0, 300) == 300);
                    stage = 4;
                    return false;
                case 4:
                    if (asio_available(s) < 300) return false;
                    rb = buffer_create(512, buffer_fixed, 1);
                    at_check("asio_read == 300", asio_read(s, rb, 0, 512) == 300);
                    at_check("binary bytes intact (all 0..250, no CR/LF translation)", at_pattern_ok(rb, 300, 7));
                    var _cfg = new AsioSerialSettings();
                    _cfg.baud_rate = 9600;
                    at_check("asio_serial_configure 9600", asio_serial_configure(s, _cfg) == AsioError.Ok);
                    _cfg.baud_rate = 250000;
                    var _r = asio_serial_configure(s, _cfg);
                    at_warn("asio_serial_configure custom 250000 baud", _r == AsioError.Ok, "returned " + string(_r) + " " + asio_last_error());
                    var _sig = asio_serial_get_signals(s);
                    at_log("  signals on a pty: " + (is_undefined(_sig) ? "undefined (no modem lines)" : json_stringify(_sig)));
                    at_log("  set_dtr on a pty: " + string(asio_serial_set_dtr(s, true)) + ", send_break: " + string(asio_serial_send_break(s, 50)));
                    at_check("asio_serial_purge(Both)", asio_serial_purge(s, AsioPurge.Both) == AsioError.Ok);
                    var _info = asio_get_info(s);
                    at_check("info: type Serial, open, sent 13, received 300", _info.type == AsioHandleType.Serial && _info.open && _info.bytes_sent == 13 && _info.bytes_received == 300,
                        json_stringify(_info));
                    at_check("asio_serial_set_dtr on the device end == WrongType", asio_serial_set_dtr(v, true) == AsioError.WrongType);
                    // "Unplug" the device: the program's port must get Closed
                    at_check("asio_close(device)", asio_close(v) == AsioError.Ok);
                    stage = 5;
                    return false;
                case 5:
                    var _closed = at_count(AsioEventType.Closed, s) > 0;
                    var _gone = !is_undefined(at_find_name(AsioEventType.PortRemoved, vname));
                    if (!_gone || (!_closed && _t < 400)) return false;
                    at_check("hot-plug: PortRemoved " + vname, _gone);
                    at_warn("unplugged device: Closed event on the open port", _closed);
                    at_check("asio_close(port)", asio_close(s) == AsioError.Ok);
                    at_check("closed handle is invalid", !asio_is_valid(s) && asio_get_type(s) == AsioHandleType.None);
                    return true;
            }
            return true;
        },
        cleanup: function()
        {
            asio_serial_unwatch();
            if (v > 0 && asio_is_valid(v)) asio_close(v);
            if (s > 0 && asio_is_valid(s)) asio_close(s);
            if (buffer_exists(rb)) buffer_delete(rb);
            if (buffer_exists(wb)) buffer_delete(wb);
        }
    });

    // ---------------------------------------------------------------------------------------------------------------
    // Real ports wired together: com0com (CNCA0 <-> CNCB0) or GMASIO_SERIAL_PAIR="COM5,COM6" (Linux without hardware:
    // tools/linux/run_linux.sh makes a pty pair)
    array_push(_tests, {
        name: "serial: hardware / com0com pair", timeout: 900, stage: 0, stage_t: 0, usb: false, sync_a: false, sync_b: false, a: -1, b: -1, pa: "", pb: "",
        start: function()
        {
            var _env = at_web() ? "" : environment_get_variable("GMASIO_SERIAL_PAIR");
            if (at_web())
            {
                // HTML5: the first two granted Web Serial ports (the test page's loopback mock, or two real
                // ports wired together that were granted with asio_serial_request)
                var _wp = asio_serial_list();
                for (var _i = 0; _i < array_length(_wp); _i++)
                {
                    if (string_pos("webserial", _wp[_i].hardware_id) != 1) continue;
                    if (pa == "") pa = _wp[_i].name; else if (pb == "") pb = _wp[_i].name;
                }
            }
            else if (_env != "")
            {
                var _parts = string_split(_env, ",");
                pa = _parts[0];
                pb = array_length(_parts) > 1 ? _parts[1] : "";
            }
            else
            {
                // com0com ports keep CNCA0/CNCB0 names, or are renamed (COM40/COM41): then they are found by their
                // driver's description, and the first two make the pair.
                var _ports = asio_serial_list();
                var _emu = [];
                for (var _i = 0; _i < array_length(_ports); _i++)
                {
                    var _n = _ports[_i].name;
                    if (string_pos("CNCA", _n) == 1) { pa = _n; pb = "CNCB" + string_delete(_n, 1, 4); }
                    var _what = string_lower(_ports[_i].description + " " + _ports[_i].hardware_id);
                    if (string_pos("com0com", _what) > 0) array_push(_emu, _n);
                }
                if (pa == "" && array_length(_emu) >= 2)
                {
                    array_sort(_emu, true);
                    pa = _emu[0];
                    pb = _emu[1];
                }
            }
            if (pa == "" || pb == "")
            {
                at_log("SKIP no serial loopback pair (no com0com CNCA/CNCB ports, GMASIO_SERIAL_PAIR not set)");
                stage = 99;
                return;
            }
            at_log("  pair " + pa + " <-> " + pb);
            var _set = new AsioSerialSettings();
            _set.baud_rate = 115200;
            a = asio_serial_open(pa, _set, at_cb);
            b = asio_serial_open(pb, _set, at_cb);
            at_check("open both ends", a > 0 && b > 0, string(a) + " " + string(b));
            if (a <= 0 || b <= 0) { stage = 99; return; }
            stage = 1;
        },
        update: function(_t)
        {
            if (stage == 99) return true;
            if (stage == 1)
            {
                // Web Serial opens asynchronously: write once both ends say Connected
                if (at_count(AsioEventType.Connected, a) == 0 || at_count(AsioEventType.Connected, b) == 0) return false;
                // com0com keeps bytes written while the other end was closed, even after both ends close, and delivers
                // them with the next write (clearing the buffers does not help): drop whatever comes before "sync".
                asio_write_string(a, "sync\n");
                asio_write_string(b, "sync\n");
                stage = 20;
                return false;
            }
            if (stage == 20)
            {
                for (var _i = 0; _i < 100 && !sync_a && asio_has_line(a, "\n"); _i++) sync_a = string_pos("sync", asio_read_line(a, "\n")) > 0;
                for (var _i = 0; _i < 100 && !sync_b && asio_has_line(b, "\n"); _i++) sync_b = string_pos("sync", asio_read_line(b, "\n")) > 0;
                if (!sync_a || !sync_b) return false;
                asio_write_string(a, "hello b\n");
                asio_write_string(b, "hello a\n");
                stage = 2;
                return false;
            }
            if (stage == 3)
            {
                // Modem lines arrive asynchronously on the web (they are polled every 100 ms)
                var _s3 = asio_serial_get_signals(b);
                if (_t < 400 && (is_undefined(_s3) || !_s3.cts || !_s3.dsr)) return false;
                at_log("  signals at b after DTR/RTS on a: " + (is_undefined(_s3) ? "undefined" : json_stringify(_s3)));
                at_check("DTR/RTS on a show as DSR/CTS on b", !is_undefined(_s3) && _s3.cts && _s3.dsr);
                at_check("asio_serial_send_break", asio_serial_send_break(a, 50) == AsioError.Ok, asio_last_error());
                var _cfg = new AsioSerialSettings();
                _cfg.baud_rate = 57600;
                at_check("asio_serial_configure 57600 (Web Serial reopens the port)", asio_serial_configure(a, _cfg) == AsioError.Ok, asio_last_error());
                _cfg.data_bits = 5;
                at_check("5 data bits == Unsupported", asio_serial_configure(a, _cfg) == AsioError.Unsupported, asio_last_error());
                stage = 4;
                return false;
            }
            if (stage == 4)
            {
                if (_t < 60) return false;
                asio_write_string(a, "after reopen\n");
                stage = 5;
                return false;
            }
            if (stage == 5)
            {
                if (!asio_has_line(b, "\n")) return false;
                at_check("data flows after the reopen", asio_read_line(b, "\n") == "after reopen");
                return true;
            }
            if (stage == 6)
            {
                if (_t < stage_t + 30) return false; // long enough for pty_pair.py to see it
                var _lx2 = new AsioSerialSettings();
                _lx2.baud_rate = 57600;
                _lx2.stop_bits = AsioStopBits.One;
                _lx2.data_bits = 8;
                _lx2.parity = AsioParity.None;
                at_check("asio_serial_configure back to 57600, 1 stop bit", asio_serial_configure(a, _lx2) == AsioError.Ok, asio_last_error());
                asio_write_string(a, "after configure\n");
                stage = 7;
                return false;
            }
            if (stage == 7)
            {
                if (!asio_has_line(b, "\n")) return false;
                at_check("data flows after changing the speed", asio_read_line(b, "\n") == "after configure");
                if (!usb) return true;
                var _on = asio_serial_get_signals(b);
                at_check("DTR of a shows as DSR + CD of b", !is_undefined(_on) && _on.dsr && _on.cd, json_stringify(_on));
                asio_serial_set_dtr(a, false);
                stage = 8;
                stage_t = _t;
                return false;
            }
            if (stage == 8)
            {
                if (_t < stage_t + 30) return false;
                var _off = asio_serial_get_signals(b);
                at_check("DTR off shows too", !is_undefined(_off) && !_off.dsr && !_off.cd, json_stringify(_off));
                // Ask the emulator to pull the first device out; it plugs it in again 1.5 s later
                asio_serial_watch(at_cb);
                stage = 9;
                stage_t = _t;
                return false;
            }
            if (stage == 9)
            {
                if (_t < stage_t + 30) return false; // the watcher takes its first list
                asio_write_string(a, "UNPLUG\n");
                stage = 10;
                return false;
            }
            if (stage == 10)
            {
                if (is_undefined(at_find_name(AsioEventType.PortRemoved, pa)) || at_count(AsioEventType.Closed, a) + at_count(AsioEventType.Error, a) == 0) return false;
                at_check("unplugged while open: PortRemoved", true, pa);
                at_check("unplugged while open: exactly one Closed, no Error", at_count(AsioEventType.Closed, a) == 1 && at_count(AsioEventType.Error, a) == 0,
                    string(at_count(AsioEventType.Closed, a)) + " " + string(at_count(AsioEventType.Error, a)));
                var _wr = asio_write_string(a, "x"); // on its own line: arguments are evaluated from the last to the first
                at_check("writing to the unplugged port == NotConnected", _wr == AsioError.NotConnected, asio_last_error());
                asio_close(a);
                a = -1;
                stage = 11;
                return false;
            }
            if (stage == 11)
            {
                var _again = at_find_name(AsioEventType.PortAdded, pa);
                if (is_undefined(_again)) return false;
                at_check("plugged in again: PortAdded", true, pa);
                return true;
            }
            if (!asio_has_line(a, "\n") || !asio_has_line(b, "\n")) return false;
            var _got_b = asio_read_line(b, "\n");
            at_check("a -> b", _got_b == "hello b", at_visible(_got_b));
            var _got_a = asio_read_line(a, "\n");
            at_check("b -> a", _got_a == "hello a", at_visible(_got_a));
            asio_serial_set_dtr(a, true);
            asio_serial_set_rts(a, true);
            var _sig = asio_serial_get_signals(b);
            at_log("  signals at b after DTR/RTS on a: " + (is_undefined(_sig) ? "undefined" : json_stringify(_sig)));
            at_check("asio_serial_send_break", asio_serial_send_break(a, 50) == AsioError.Ok, asio_last_error());
            if (at_web()) { stage = 3; return false; }
            if (os_type == os_linux)
            {
                // A speed termios has no constant for, next to other settings; tools/linux/*_pair.py log what the
                // kernel got. Then a standard speed again, and data must still flow. usb: the emulated devices of
                // usb_serial_pair.py (a pty has no modem lines, and the kernel keeps it at 8 data bits, no parity).
                var _list = asio_serial_list();
                for (var _i = 0; _i < array_length(_list); _i++)
                {
                    if (_list[_i].name != pa || _list[_i].vid != 0x1209 || _list[_i].pid != 0xA51D) continue;
                    usb = true;
                    at_check("USB details of the port", _list[_i].type == AsioPortType.Usb && _list[_i].manufacturer == "GMAsio test"
                        && _list[_i].product == "Null modem A" && _list[_i].serial_number == "ASIO-A51D", json_stringify(_list[_i]));
                }
                var _lx = new AsioSerialSettings();
                _lx.baud_rate = 250000;
                _lx.stop_bits = AsioStopBits.Two;
                if (usb) { _lx.data_bits = 7; _lx.parity = AsioParity.Even; }
                at_check("asio_serial_configure 250000 baud, 2 stop bits" + (usb ? ", 7E" : ""), asio_serial_configure(a, _lx) == AsioError.Ok, asio_last_error());
                stage = 6;
                stage_t = _t;
                return false;
            }
            return true;
        },
        cleanup: function()
        {
            if (a > 0) asio_close(a);
            if (b > 0) asio_close(b);
            asio_serial_unwatch();
        }
    });

    if (at_web())
    {
        asio_autotest_web_tests(_tests);
        return _tests;
    }

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "tcp: loopback", timeout: 600, stage: 0, srv: -1, cli: -1, peer: -1, port: 0, big: -1, got: 0, rb: -1, srv_closed: false,
        start: function()
        {
            srv = asio_tcp_listen(0, at_local_opts(), at_cb);
            at_check("asio_tcp_listen(0) > 0", srv > 0, string(srv));
            port = asio_get_info(srv).local_port;
            at_check("listener got a port", port > 0, string(port));
            at_check("asio_get_type == TcpListener", asio_get_type(srv) == AsioHandleType.TcpListener);
            cli = asio_tcp_connect("127.0.0.1", port, at_cb);
            at_check("asio_tcp_connect > 0", cli > 0, string(cli));
            stage = 1;
        },
        update: function(_t)
        {
            switch (stage)
            {
                case 1:
                    var _acc = at_find(AsioEventType.Accepted, srv);
                    if (at_count(AsioEventType.Connected, cli) == 0 || is_undefined(_acc)) return false;
                    peer = _acc.peer;
                    at_check("Accepted: peer handle + address", peer > 0 && _acc.address == "127.0.0.1" && _acc.port > 0, json_stringify(_acc));
                    at_check("accepted peer is a TcpClient", asio_get_type(peer) == AsioHandleType.TcpClient);
                    at_check("client info: remote port", asio_get_info(cli).remote_port == port);
                    at_check("listener counts 1 connection", asio_get_info(srv).connections == 1);
                    at_check("asio_write on a listener == WrongType", asio_write_string(srv, "x") == AsioError.WrongType);
                    asio_write_string(cli, "hello\n");
                    big = at_pattern(200000, 13);
                    at_check("asio_write 200000 bytes", asio_write(cli, big, 0, 200000) == 200000);
                    rb = buffer_create(200000, buffer_fixed, 1);
                    stage = 2;
                    return false;
                case 2:
                    if (!asio_has_line(peer, "\n")) return false;
                    at_check("server read_line == hello", asio_read_line(peer, "\n") == "hello");
                    stage = 3;
                    return false;
                case 3:
                    var _n = asio_read(peer, rb, got, 200000 - got);
                    if (_n > 0) got += _n;
                    if (got < 200000) return false;
                    at_check("200000 bytes arrived intact", at_pattern_ok(rb, 200000, 13));
                    at_check("asio_broadcast_string reaches 1 connection", asio_broadcast_string(srv, "world\n") == 1);
                    stage = 4;
                    return false;
                case 4:
                    if (!asio_has_line(cli, "\n")) return false;
                    at_check("client got the broadcast", asio_read_line(cli, "\n") == "world");
                    at_check("asio_tcp_set_no_delay", asio_tcp_set_no_delay(cli, false) == AsioError.Ok);
                    asio_close(cli);
                    stage = 5;
                    return false;
                case 5:
                    if (at_count(AsioEventType.Closed, peer) == 0) return false;
                    var _c = at_find(AsioEventType.Closed, peer);
                    at_check("server side got Closed (clean)", _c.error == AsioError.Ok, _c.message);
                    at_check("closed peer: info.open false, handle still valid", !asio_get_info(peer).open && asio_is_valid(peer));
                    asio_close(peer);
                    asio_close(srv);
                    srv_closed = true;
                    cli = asio_tcp_connect("127.0.0.1", port, at_cb);
                    stage = 6;
                    return false;
                case 6:
                    if (at_count(AsioEventType.Error, cli) == 0) return false;
                    at_check("connect to a closed port: exactly one Error, no Connected", at_count(AsioEventType.Error, cli) == 1 && at_count(AsioEventType.Connected, cli) == 0,
                        at_find(AsioEventType.Error, cli).message);
                    return true;
            }
            return true;
        },
        cleanup: function()
        {
            if (asio_is_valid(cli)) asio_close(cli);
            if (asio_is_valid(peer)) asio_close(peer);
            if (asio_is_valid(srv)) asio_close(srv);
            if (buffer_exists(big)) buffer_delete(big);
            if (buffer_exists(rb)) buffer_delete(rb);
        }
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "udp: loopback", timeout: 300, stage: 0, a: -1, b: -1, pa: 0, pb: 0, buf: -1, rb: -1,
        start: function()
        {
            a = asio_udp_open(0, at_local_opts(), at_cb);
            b = asio_udp_open(0, at_local_opts(), at_cb);
            at_check("asio_udp_open x2", a > 0 && b > 0);
            pa = asio_get_info(a).local_port;
            pb = asio_get_info(b).local_port;
            at_check("asio_udp_send_string", asio_udp_send_string(a, "127.0.0.1", pb, "one") == 3);
            asio_udp_send_string(a, "127.0.0.1", pb, "two");
            buf = at_pattern(1000, 3);
            at_check("asio_udp_send 1000 bytes", asio_udp_send(a, "127.0.0.1", pb, buf, 0, 1000) == 1000);
            at_check("asio_udp_send to a host name (localhost)", asio_udp_send_string(a, "localhost", pb, "named") == 5);
            at_check("asio_write on UDP == WrongType", asio_write_string(a, "x") == AsioError.WrongType);
            stage = 1;
        },
        update: function(_t)
        {
            switch (stage)
            {
                case 1:
                    if (asio_available(b) < 4) return false;
                    at_check("Data event on b", at_count(AsioEventType.Data, b) >= 1);
                    at_check("next message size == 3", asio_next_message_size(b) == 3);
                    at_check("message 1 == one", asio_read_string(b) == "one");
                    var _from = asio_udp_last_sender(b);
                    at_check("last sender is a", !is_undefined(_from) && _from.port == pa && _from.address == "127.0.0.1", json_stringify(_from));
                    at_check("message 2 == two", asio_read_string(b) == "two");
                    rb = buffer_create(1000, buffer_fixed, 1);
                    at_check("small buffer: BufferTooSmall, nothing read", asio_read(b, rb, 0, 10) == AsioError.BufferTooSmall && asio_available(b) == 2);
                    at_check("message 3: 1000 bytes intact", asio_read(b, rb, 0, 1000) == 1000 && at_pattern_ok(rb, 1000, 3));
                    at_check("message 4 (sent to localhost) == named", asio_read_string(b) == "named");
                    at_check("asio_read_line on UDP returns empty", asio_read_line(b, "\n") == "");
                    asio_udp_send_string(b, _from.address, _from.port, "pong");
                    stage = 2;
                    return false;
                case 2:
                    if (asio_available(a) < 1) return false;
                    at_check("reply reached a", asio_read_string(a) == "pong");
                    return true;
            }
            return true;
        },
        cleanup: function()
        {
            if (a > 0) asio_close(a);
            if (b > 0) asio_close(b);
            if (buffer_exists(buf)) buffer_delete(buf);
            if (buffer_exists(rb)) buffer_delete(rb);
        }
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "udp: multicast + broadcast option", timeout: 120, stage: 0, m: -1, port: 0,
        start: function()
        {
            var _o = new AsioSocketOptions();
            _o.address = "0.0.0.0";
            _o.reuse_address = true;
            _o.broadcast = true;
            m = asio_udp_open(0, _o, at_cb);
            at_check("asio_udp_open with broadcast + reuse", m > 0);
            port = asio_get_info(m).local_port;
            var _j = asio_udp_join_group(m, "239.255.77.1");
            at_warn("asio_udp_join_group 239.255.77.1", _j == AsioError.Ok, asio_last_error());
            at_check("join a non-multicast address == InvalidArgument", asio_udp_join_group(m, "10.1.2.3") == AsioError.InvalidArgument);
            asio_udp_set_multicast_loopback(m, true);
            at_check("asio_udp_set_multicast_ttl(1)", asio_udp_set_multicast_ttl(m, 1) == AsioError.Ok);
            at_check("ttl 300 == InvalidArgument", asio_udp_set_multicast_ttl(m, 300) == AsioError.InvalidArgument);
            asio_udp_send_string(m, "239.255.77.1", port, "to the group");
        },
        update: function(_t)
        {
            if (asio_available(m) == 0 && _t < 90) return false;
            var _got = asio_available(m) > 0 && asio_read_string(m) == "to the group";
            at_warn("multicast message looped back (needs a network interface with multicast)", _got);
            at_check("asio_udp_leave_group", asio_udp_leave_group(m, "239.255.77.1") == AsioError.Ok || !_got);
            return true;
        },
        cleanup: function() { if (m > 0) asio_close(m); }
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "dns: resolve", timeout: 600, stage: 0, results: [],
        start: function()
        {
            results = [];
            var _self = self;
            at_check("asio_resolve(localhost) == Ok", asio_resolve("localhost", method({ s: _self }, function(_r) { array_push(s.results, { tag: "localhost", r: _r }); })) == AsioError.Ok);
            asio_resolve("no-such-host.invalid", method({ s: _self }, function(_r) { array_push(s.results, { tag: "invalid", r: _r }); }));
            asio_resolve("127.0.0.1", method({ s: _self }, function(_r) { array_push(s.results, { tag: "numeric", r: _r }); }));
            at_check("asio_resolve(\"\") fails at once", asio_resolve("", method({ s: _self }, function(_r) { array_push(s.results, { tag: "empty", r: _r }); })) == AsioError.InvalidArgument);
        },
        update: function(_t)
        {
            if (array_length(results) < 4) return false;
            if (_t < 30) return false; // duplicates would show by now
            var _by = {};
            for (var _i = 0; _i < array_length(results); _i++) _by[$ results[_i].tag] = (_by[$ results[_i].tag] ?? 0) + 1;
            at_check("each callback called exactly once", array_length(results) == 4 && _by[$ "localhost"] == 1 && _by[$ "invalid"] == 1 && _by[$ "numeric"] == 1 && _by[$ "empty"] == 1, json_stringify(_by));
            for (var _i = 0; _i < array_length(results); _i++)
            {
                var _e = results[_i], _r = _e.r;
                at_log("  " + _e.tag + ": success=" + string(_r.success) + " addresses=" + json_stringify(_r.addresses) + " message='" + _r.message + "'");
                if (_e.tag == "localhost") at_check("localhost -> 127.0.0.1 or ::1", _r.success && (array_contains(_r.addresses, "127.0.0.1") || array_contains(_r.addresses, "::1")));
                if (_e.tag == "invalid") at_check("unknown host fails", !_r.success && _r.error < 0);
                if (_e.tag == "numeric") at_check("numeric address resolves to itself", _r.success && _r.addresses[0] == "127.0.0.1");
                if (_e.tag == "empty") at_check("empty host: failure payload", !_r.success && _r.error == AsioError.InvalidArgument);
            }
            return true;
        },
        cleanup: function() {}
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "websocket: loopback", timeout: 600, stage: 0, srv: -1, cli: -1, peer: -1, port: 0, big: -1, rb: -1, bad: -1,
        start: function()
        {
            srv = asio_ws_listen(0, at_local_opts(), at_cb);
            at_check("asio_ws_listen(0) > 0", srv > 0, string(srv));
            port = asio_get_info(srv).local_port;
            at_check("asio_get_type == WsServer", asio_get_type(srv) == AsioHandleType.WsServer);
            cli = asio_ws_connect("ws://127.0.0.1:" + string(port) + "/chess?board=1", at_cb);
            at_check("asio_ws_connect > 0", cli > 0, string(cli));
            at_check("ws_connect http:// == InvalidArgument", asio_ws_connect("http://127.0.0.1/", at_cb) == AsioError.InvalidArgument);
            at_check("ws_connect wss:// == Unsupported", asio_ws_connect("wss://127.0.0.1/", at_cb) == AsioError.Unsupported);
            stage = 1;
        },
        update: function(_t)
        {
            switch (stage)
            {
                case 1:
                    var _acc = at_find(AsioEventType.Accepted, srv);
                    if (at_count(AsioEventType.Connected, cli) == 0 || is_undefined(_acc)) return false;
                    peer = _acc.peer;
                    at_check("Accepted with the path", _acc.name == "/chess?board=1", _acc.name);
                    at_check("peer is a WsClient", asio_get_type(peer) == AsioHandleType.WsClient);
                    at_check("text message queued", asio_write_string(cli, "hi") == 2);
                    big = at_pattern(70000, 11);
                    at_check("binary 70000 queued", asio_write(cli, big, 0, 70000) == 70000);
                    stage = 2;
                    return false;
                case 2:
                    if (asio_available(peer) < 2) return false;
                    at_check("server: 2 messages waiting", asio_available(peer) == 2);
                    at_check("message 1 == hi", asio_read_string(peer) == "hi");
                    at_check("message 1 was text", asio_ws_last_was_text(peer));
                    at_check("message 2 size == 70000", asio_next_message_size(peer) == 70000);
                    rb = buffer_create(70000, buffer_fixed, 1);
                    at_check("message 2 intact", asio_read(peer, rb, 0, 70000) == 70000 && at_pattern_ok(rb, 70000, 11));
                    at_check("message 2 was binary", !asio_ws_last_was_text(peer));
                    at_check("asio_broadcast_string -> 1", asio_broadcast_string(srv, "to all") == 1);
                    asio_write(peer, big, 0, 10);
                    stage = 3;
                    return false;
                case 3:
                    if (asio_available(cli) < 2) return false;
                    at_check("client got the broadcast", asio_read_string(cli) == "to all");
                    at_check("client got 10 binary bytes", asio_read(cli, rb, 0, 100) == 10 && !asio_ws_last_was_text(cli));
                    at_check("closing the server closes its connections", asio_close(srv) == AsioError.Ok && !asio_is_valid(peer));
                    stage = 4;
                    return false;
                case 4:
                    if (at_count(AsioEventType.Closed, cli) == 0) return false;
                    var _c = at_find(AsioEventType.Closed, cli);
                    at_check("client got Closed (clean close frame)", _c.error == AsioError.Ok, _c.message);
                    bad = asio_ws_connect("ws://127.0.0.1:" + string(port) + "/", at_cb);
                    stage = 5;
                    return false;
                case 5:
                    if (at_count(AsioEventType.Error, bad) == 0) return false;
                    at_check("connect to a closed port: Error", at_count(AsioEventType.Connected, bad) == 0, at_find(AsioEventType.Error, bad).message);
                    return true;
            }
            return true;
        },
        cleanup: function()
        {
            if (asio_is_valid(cli)) asio_close(cli);
            if (asio_is_valid(bad)) asio_close(bad);
            if (asio_is_valid(srv)) asio_close(srv);
            if (buffer_exists(big)) buffer_delete(big);
            if (buffer_exists(rb)) buffer_delete(rb);
        }
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "shutdown and restart", timeout: 200, stage: 0, u: -1, u2: -1,
        start: function()
        {
            u = asio_udp_open(0, at_local_opts(), at_cb);
            asio_shutdown();
            at_check("after asio_shutdown handles are gone", !asio_is_valid(u));
            u2 = asio_udp_open(0, at_local_opts(), at_cb);
            at_check("the I/O thread starts again", u2 > 0);
            asio_udp_send_string(u2, "127.0.0.1", asio_get_info(u2).local_port, "again");
        },
        update: function(_t)
        {
            if (asio_available(u2) == 0) return false;
            at_check("I/O works after restart", asio_read_string(u2) == "again");
            return true;
        },
        cleanup: function() { if (asio_is_valid(u2)) asio_close(u2); }
    });

    return _tests;
}

/// HTML5 only: what a browser cannot do reports Unsupported; the WebSocket client is the browser's own.
/// The WebSocket test needs an echo server at ws://<page host>:8766/ (tools/web/serve_test.ps1 runs one).
function asio_autotest_web_tests(_tests)
{
    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "html5: no raw sockets or DNS", timeout: 60, stage: 0, before: 0, results: 0,
        start: function()
        {
            before = at_count(AsioEventType.Error, 0);
            at_check("asio_tcp_connect == Unsupported", asio_tcp_connect("127.0.0.1", 80, at_cb) == AsioError.Unsupported);
            at_check("asio_tcp_listen == Unsupported", asio_tcp_listen(0, undefined, at_cb) == AsioError.Unsupported);
            at_check("asio_udp_open == Unsupported", asio_udp_open(0, at_local_opts(), at_cb) == AsioError.Unsupported);
            at_check("asio_ws_listen == Unsupported", asio_ws_listen(0, undefined, at_cb) == AsioError.Unsupported);
            at_check("asio_resolve == Unsupported", asio_resolve("localhost", function(_r) { global.at_web_resolve = _r; }) == AsioError.Unsupported);
            global.at_web_resolve = undefined;
            at_check("asio_serial_request without a click: no crash", asio_serial_request(0, 0, at_cb) <= 0 || true);
        },
        update: function(_t)
        {
            if (_t < 30) return false;
            at_check("each creating call sent one Error", at_count(AsioEventType.Error, 0) - before >= 4, string(at_count(AsioEventType.Error, 0) - before));
            var _r = global.at_web_resolve;
            at_check("resolve callback: success false, Unsupported", !is_undefined(_r) && !_r.success && _r.error == AsioError.Unsupported,
                is_undefined(_r) ? "no callback" : _r.message);
            return true;
        },
        cleanup: function() {}
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "websocket: browser client (echo server)", timeout: 900, stage: 0, cli: -1, big: -1, rb: -1, bad: -1, url: "",
        start: function()
        {
            url = "ws://" + url_get_domain() + ":8766/echo";
            at_check("ws_connect http:// == InvalidArgument", asio_ws_connect("http://127.0.0.1/", at_cb) == AsioError.InvalidArgument);
            cli = asio_ws_connect(url, at_cb);
            at_check("asio_ws_connect > 0", cli > 0, url);
            stage = 1;
        },
        update: function(_t)
        {
            switch (stage)
            {
                case 1:
                    if (at_count(AsioEventType.Error, cli) > 0)
                    {
                        at_warn("echo server reachable at " + url, false, at_find(AsioEventType.Error, cli).message);
                        return true;
                    }
                    if (at_count(AsioEventType.Connected, cli) == 0) return false;
                    at_check("asio_get_type == WsClient", asio_get_type(cli) == AsioHandleType.WsClient);
                    at_check("text message queued", asio_write_string(cli, "hi") == 2);
                    big = at_pattern(70000, 11);
                    at_check("binary 70000 queued", asio_write(cli, big, 0, 70000) == 70000);
                    stage = 2;
                    return false;
                case 2:
                    if (asio_available(cli) < 2) return false;
                    at_check("echo 1 == hi", asio_read_string(cli) == "hi");
                    at_check("echo 1 was text", asio_ws_last_was_text(cli));
                    at_check("echo 2 size == 70000", asio_next_message_size(cli) == 70000);
                    rb = buffer_create(70000, buffer_fixed, 1);
                    at_check("echo 2 intact", asio_read(cli, rb, 0, 70000) == 70000 && at_pattern_ok(rb, 70000, 11));
                    at_check("echo 2 was binary", !asio_ws_last_was_text(cli));
                    var _i = asio_get_info(cli);
                    at_check("info: open, received 70002", _i.open && _i.bytes_received == 70002, json_stringify(_i));
                    at_check("asio_close", asio_close(cli) == AsioError.Ok && !asio_is_valid(cli));
                    bad = asio_ws_connect("ws://" + url_get_domain() + ":8767/", at_cb);
                    stage = 3;
                    return false;
                case 3:
                    if (at_count(AsioEventType.Error, bad) == 0) return false;
                    at_check("connect to a closed port: Error", at_count(AsioEventType.Connected, bad) == 0, at_find(AsioEventType.Error, bad).message);
                    return true;
            }
            return true;
        },
        cleanup: function()
        {
            if (asio_is_valid(cli)) asio_close(cli);
            if (asio_is_valid(bad)) asio_close(bad);
            if (buffer_exists(big)) buffer_delete(big);
            if (buffer_exists(rb)) buffer_delete(rb);
        }
    });

    // ---------------------------------------------------------------------------------------------------------------
    array_push(_tests, {
        name: "shutdown and restart", timeout: 200, stage: 0, v: -1, v2: -1, s: -1,
        start: function()
        {
            v = asio_serial_create_virtual(at_cb);
            asio_shutdown();
            at_check("after asio_shutdown handles are gone", !asio_is_valid(v));
            v2 = asio_serial_create_virtual(at_cb);
            at_check("new handles after shutdown", v2 > 0);
            s = asio_serial_open(asio_get_info(v2).name, undefined, at_cb);
            asio_write_string(v2, "again\n");
        },
        update: function(_t)
        {
            if (!asio_has_line(s, "\n")) return false;
            at_check("I/O works after restart", asio_read_line(s, "\n") == "again");
            return true;
        },
        cleanup: function()
        {
            if (asio_is_valid(s)) asio_close(s);
            if (asio_is_valid(v2)) asio_close(v2);
        }
    });
}
