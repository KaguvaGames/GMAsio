/// GMAsio demo app: persistent; footer (version + last error), Esc back to the menu, the unattended autotest.
global.asio_msg = "";
global.asio_version = asio_get_version();
show_debug_message("[GMAsio demo] " + global.asio_version);

// GMASIO_AUTOTEST=1 (or -asio_autotest on the command line, ?asio_autotest=1 in a browser) runs every loopback check, visits every demo, quits
autotest = environment_get_variable("GMASIO_AUTOTEST") != "";
// HTML5: the page URL's query is the parameter list (index.html?asio_autotest=1; the runner needs the =)
for (var _i = 0; _i <= parameter_count(); _i++)
{
    var _arg = parameter_string(_i);
    if (_arg == "-asio_autotest" || string_pos("asio_autotest", _arg) == 1) autotest = true;
}
global.asio_autotest_active = autotest;
if (autotest) asio_autotest_begin();
