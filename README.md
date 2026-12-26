# GMAsio

Serial ports, TCP, UDP, DNS and WebSockets for GameMaker, built on **Boost.Asio** (and **Boost.Beast** for
WebSockets). An extgen extension (`spec.gmidl` → generated glue; hand code in `src/`).

It replaces the old `RS232` extension (Boost.Asio `serial_port` + a hand-written DLL): serial ports are now one feature of
the Asio extension, next to Asio's networking.

| Feature | Functions | Windows | macOS | Linux | HTML5 (browser) |
|---|---|---|---|---|---|
| Serial ports: list with USB VID/PID, serial number, maker; hot-plug; open with baud / data bits / parity / stop bits / flow control; async read; write; DTR / RTS / break; CTS / DSR / RI / CD; purge | `asio_serial_*` | autotested (com0com pair) | autotested (virtual port) | autotested (virtual port, pty pair, emulated USB devices) | Web Serial: autotested with a loopback mock; ports need `asio_serial_request` (see below) |
| Ask the user for a port (browser chooser) | `asio_serial_request` | `Unsupported` (no need) | `Unsupported` (no need) | `Unsupported` (no need) | yes, right after a click |
| Virtual serial port (pseudo terminal): emulate a device, test without hardware | `asio_serial_create_virtual` | `Unsupported` (use com0com) | yes | yes, autotested | yes (an in-page pair, `virtual:N`) |
| TCP client + listener | `asio_tcp_*` | autotested | autotested | autotested | `Unsupported` |
| UDP: unicast, broadcast, multicast | `asio_udp_*` | autotested | autotested (multicast loop-back warns: see below) | autotested | `Unsupported` |
| DNS | `asio_resolve` | autotested | autotested | autotested | `Unsupported` |
| WebSocket client (`ws://`) | `asio_ws_connect` | autotested | autotested | autotested | the browser's WebSocket (also `wss://`) |
| WebSocket server | `asio_ws_listen` | autotested | autotested | autotested | `Unsupported` |
| Shared stream / message I/O | `asio_read*`, `asio_write*`, `asio_broadcast*`, `asio_close`, `asio_get_info` | | | | |

Not in this version: TLS on desktop (`wss://`, TLS sockets), Unix domain sockets / named pipes, process signals, iOS
and consoles (every call returns `undefined` there). On **Android**, serial ports go through the separate
**UsbSerialForAndroid** extension (`usb_serial_*`) (see below).

## When to use it

**A good choice for:**

- Talking to an Arduino or another serial device on Windows, macOS, Linux and in Chrome, Edge or Opera on a computer.
- Tools and desktop games that want TCP, UDP, WebSockets and address lookup with one callback style, off the game's own thread.

**Better with something else:**

- Ordinary online games: GameMaker's own network functions do TCP, UDP and WebSockets, also on phones, with nothing to add.
- Secure connections (wss or TLS) on a computer: this version has none. GameMaker's own WebSockets have wss.
- Serial devices on Android: use UsbSerialForAndroid. This one has no Android or iOS version.

## How it works

- Every port, socket and server is a **handle** (an integer > 0). Creating one returns the handle or a negative
  `AsioError`; the other calls return an `AsioError` (`Ok` = 0) and `asio_last_error()` says why.
- All I/O runs on the extension's own thread. You pass a **callback** when you create a handle; it is called on the
  main thread (next frame, through ExtensionCore) with an `AsioEvent`: `Connected`, `Data`, `Accepted`, `Closed`,
  `Error`, `PortAdded`, `PortRemoved`. Creating calls that fail call the callback once with `Error` (handle 0) too.
- Received bytes wait in the handle until you read them (`asio_read` into a buffer, `asio_read_string`,
  `asio_read_line`). A `Data` event comes once per burst: after you read, the next arrival sends another.
- Streams (serial, TCP) are byte streams; UDP and WebSocket keep message boundaries (one read = one message;
  `asio_udp_last_sender`, `asio_ws_last_was_text`).
- A listener / WebSocket server reports each connection as `Accepted` (`event.peer` = its handle, with the same
  callback). `asio_broadcast_string(listener, text)` sends to all of them; closing the listener closes them.

```gml
// An Arduino on a USB port: open it at 115200 and print every line it sends
var _ports = asio_serial_list();
for (var _i = 0; _i < array_length(_ports); _i++)
{
    if (_ports[_i].vid == 0x2341)   // Arduino
    {
        var _set = new AsioSerialSettings();
        _set.baud_rate = 115200;
        port = asio_serial_open(_ports[_i].name, _set, function(_ev)
        {
            if (_ev.type == AsioEventType.Data)
                while (asio_has_line(_ev.handle, "\n")) show_debug_message(asio_read_line(_ev.handle, "\r\n"));
            if (_ev.type == AsioEventType.Closed) show_debug_message("unplugged");
        });
    }
}
asio_write_string(port, "LED ON\n");
```

## In a browser (HTML5)

The same functions run in a browser through `extensions/GMAsio/GMAsio_html5.js` (the extension's HTML5 file). Serial
ports use **Web Serial**: Chrome, Edge and Opera on desktop, on a page served over `https://` or from `localhost`.
Firefox, Safari and phones have no Web Serial: there `asio_serial_request` / `asio_serial_open` answer `Unsupported`.

What needs a person:

1. **Choosing a port.** A page cannot list the computer's ports. Call `asio_serial_request(usb_vid, usb_pid, callback)`
   from a click, tap or key press (the browser shows its chooser only within a few seconds of one; the demo's
   *Pick port* button does it). The user picks a device and clicks *Connect*. The callback gets `PortAdded` with the
   port's name (`web:1`, `web:2`, ...) or `Error`: `AccessDenied` when the user closed the chooser, or when there was
   no recent click. `vid` / `pid` (0 = any) filter the list.
2. **Nothing else.** A granted port stays granted for the site: on the next visit `asio_serial_list` shows it at once
   and `asio_serial_open` opens it without asking. Plugging it in again sends `PortAdded` to `asio_serial_watch`.

Differences from desktop:

- `asio_serial_list` shows only the ports this site was granted (plus virtual ports). Their `description`,
  `vid` / `pid` and `hardware_id` (`webserial:usb:VVVV:PPPP`) come from the browser; serial number, maker and product
  stay empty.
- Opening is asynchronous: `asio_serial_open` returns a handle at once, then `Connected` (or `Error` for that handle)
  follows. Only an unknown name (`NotFound`), a busy port or bad settings fail at once.
- Web Serial allows 7 or 8 data bits, 1 or 2 stop bits and no XON/XOFF flow control: other values answer
  `Unsupported`. `asio_serial_configure` with new line settings closes and reopens the port (it cannot change an open
  port), so a few bytes in flight can be lost.
- `asio_serial_get_signals` returns the CTS / DSR / RI / CD read last; they are refreshed every 100 ms (the browser
  only reads them asynchronously), and it is `undefined` until the first read after opening.
- Virtual ports are an in-page pair (`virtual:1`, ...): handy for testing a protocol without hardware, but no other
  program can open them.
- `asio_ws_connect` uses the browser's WebSocket (so `wss://` works here). A page served over `https://` may only
  open `wss://` sockets. TCP, UDP, DNS and `asio_ws_listen` answer `Unsupported` (and call the callback once with
  `Error`).
- The extension needs `scripts/GMAsio_web` (it ships with the extension): see the comment in it.
- To read text with `buffer_read(buffer_string)` from a buffer that `asio_read` filled, call
  `buffer_set_used_size` on it first (the HTML5 runner stops strings at the used size).

How the HTML5 file plugs into extgen's generated code (the GML wrappers stay the same on every target) is explained
at the top of `GMAsio_html5.js`. After running extgen, run `python tools/sync_html5_functions.py`: it copies the
native function list into the JS file's entry in `GMAsio.yy`.

## Repository

- `source/GMAsio_gml/` — the demo project: menu + one room per feature (Serial, TCP, UDP, WebSocket, DNS) and the
  unattended autotest (`scripts/scr_asio_autotest`).
- `source/GMAsio_gml/extensions/GMAsio/source/` — `spec.gmidl`, `config.json`, CMake, `src/native/*` (hand code),
  `code_gen/` (generated: do not edit), `third_party/CMakeLists.txt` (Boost lookup).
- `docs/extgen_docs.js` — generated API docs.
- `source/GMAsio_gml/extensions/GMAsio/GMAsio_html5.js` + `scripts/GMAsio_web` — the browser version (hand-written).
- `tools/mac/run_mac.sh`, `tools/windows/run_windows.ps1` + `run_task.ps1` — build the native library, build the demo
  with Igor and run the autotest.
- `tools/web/run_web.ps1` — builds the demo for HTML5 with Igor and runs the autotest in headless Edge (Windows, no
  other software): `serve_test.ps1` serves the page and a WebSocket echo, `mock_serial.js` adds a loopback Web Serial
  pair to the test page.
- `tools/linux/run_linux.sh`, `pty_pair.py`, `usb_serial_pair.py` — run the Linux autotest with two joined ports (see
  Autotest).
- `tools/sync_html5_functions.py` — after extgen: copies the function list to the HTML5 file entry.

## Building

1. Boost headers (1.88.0 tested; only headers, no `b2`): unzip a Boost release and pass `-DBOOST_ROOT=<folder>`, set the
   `BOOST_ROOT` environment variable, or copy it to `extensions/GMAsio/source/third_party/boost` (git-ignored).
2. `cmake --preset <win-x64-release | macos-release | linux-clang-x64-release>` then `cmake --build --preset <same>`
   in `extensions/GMAsio/source`. The library is copied next to `GMAsio.yy` (`GMAsio.dll`, `libGMAsio.dylib`
   universal arm64 + x86_64, `libGMAsio.so`). Nothing else ships: Boost is header-only here.
3. After changing `spec.gmidl`, regenerate with extgen (`extgen --config config.json` in that folder).

Linux: build on the oldest distribution you support (Ubuntu 22.04: the library then needs glibc 2.34 and nothing else
that a desktop lacks). The port list reads sysfs and leaves out the `/dev/ttyS*` entries that have no hardware; opening
`/dev/ttyUSB*` / `/dev/ttyACM*` / `/dev/ttyS*` needs the user in the `dialout` group. Desktop distributions run
ModemManager, which may talk to a newly plugged device for a few seconds if it looks like a modem.
macOS: use the `/dev/cu.*` names (what `asio_serial_list` returns).

## Autotest

`GMASIO_AUTOTEST=1` (or the command-line argument `-asio_autotest`) runs the loopback checks, visits every demo, saves
screenshots and quits. Output in the save folder: `gmasio_autotest_log.txt` (`PASS` / `FAIL` / `WARN` / `SKIP` lines,
`done pass=N fail=M warn=W` last) and `gmasio_autotest_*.png`.

- Serial: a virtual port (pty) pair on macOS / Linux: open, write both ways (text lines + 300 binary bytes), configure,
  purge, hot-plug added / removed, "unplug" → `Closed`. On Windows: real ports wired together — com0com's
  `CNCA0`/`CNCB0`, or `GMASIO_SERIAL_PAIR="COM5,COM6"` for two ports joined by a null-modem cable; skipped otherwise.
- Serial on Linux without hardware: `bash tools/linux/run_linux.sh pty <start the game>` joins two pseudo terminals
  (also logs the speed the kernel got, such as 250000 baud); `run_linux.sh usb ...` (needs `sudo`) plugs in two
  emulated CDC-ACM USB devices joined by a null-modem cable, which go through the kernel's own USB and `cdc_acm`
  drivers: VID / PID and texts, DTR -> DSR + CD, break, 7E2, unplugging an open port and plugging it in again.
- TCP: listener + client, 200 000 bytes intact, broadcast, close events, connect failure.
- UDP: boundaries, sender, `BufferTooSmall`, host-name targets, multicast (WARN only: needs a multicast-capable
  interface; the Mac mini's loop-back did not deliver it).
- DNS, WebSocket (text + 70 000-byte binary message, path, broadcast, close frames), error codes, shutdown + restart.

In a browser: open the page with `?asio_autotest=1` (the HTML5 runner reads only `name=value` parameters).
`tools/web/run_web.ps1` does it unattended in headless Edge with `&asio_mock_serial=1`, which swaps the browser's
Web Serial for a loopback pair (`web:1` <-> `web:2`, DTR -> DSR + DCD, RTS -> CTS). The browser run checks the same
serial tests (virtual pair, the Web Serial pair, signals, reopen on configure), `Unsupported` for TCP / UDP / DNS /
WebSocket server, the WebSocket client against the echo server, and shutdown + restart. The log goes to the browser
console and to the test server (`<work>\out\web_log.txt`).

## Android USB Serial

Android does not let apps open serial device files, and most phones have no kernel drivers for USB serial chips. The
separate **UsbSerialForAndroid** extension (`usb_serial_*`) talks to the USB device directly through Android's USB host
API (usb-serial-for-android drivers: FTDI, CP210x, CH34x, PL2303, CDC-ACM). GMAsio covers Windows, macOS and Linux
through the OS drivers.

The two mirror each other: `usb_serial_list/watch/open/configure/set_dtr/set_rts/send_break/get_signals/purge` and
`usb_serial_read/read_string/read_line/write/write_string/close` take the same arguments as their `asio_serial_*` /
`asio_*` twins, and the enums (error, event type, parity, stop bits, flow control, port type, purge), the settings and
event fields and the first nine port-info fields have the same names and values. The events behave the same (one
`Data` per burst, `Closed` on unplug, a failed open returns < 0 and sends one `Error` with handle 0), so one GML
wrapper can pick the prefix by `os_type` (on HTML5, `asio_serial_*` is Web Serial). Android adds `usb_serial_request_permission` / `has_permission`, parity
Mark/Space, DTR/DSR flow control and the port-info fields `driver`, `port_index`, `has_permission`.

## Support

GMAsio is free, also in games that you sell (see the licence). If it helps your game, you can support Kaguva Games
on Ko-fi: https://ko-fi.com/kaguva. Tips pay for new extensions and test devices. They are never required.

## Licence

GMAsio: free to use, also in games you sell. Your game's credits must say "Uses GMAsio by Kaguva Games". See [LICENSE](LICENSE).
