var _s = st;
asio_ui_panel(20, 20, 1240, 640, "DNS lookups");
for (var _i = 0; _i < array_length(_s.hosts); _i++)
{
    var _h = _s.hosts[_i];
    asio_ui_text(40, 60 + _i * 60, _h, ASIO_COL_ACCENT);
    asio_ui_text(60, 84 + _i * 60, string_copy(_s.results[$ _h] ?? "", 1, 140), ASIO_COL_TEXT);
}
if (asio_ui_button(40, 600, 200, 44, "Look up again")) _s.lookup();
