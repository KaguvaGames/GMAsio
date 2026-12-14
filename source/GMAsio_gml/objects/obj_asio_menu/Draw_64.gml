asio_ui_text(60, 40, "GMAsio demos", ASIO_COL_ACCENT);
asio_ui_text(60, 70, "Serial ports, TCP, UDP, DNS and WebSockets for GameMaker (Boost.Asio + Boost.Beast)", ASIO_COL_DIM);
for (var _i = 0; _i < array_length(demos); _i++)
{
    var _d = demos[_i], _y = 130 + _i * 90;
    if (asio_ui_button(60, _y, 280, 64, _d.name)) room_goto(_d.rm);
    asio_ui_text(370, _y + 20, _d.info, ASIO_COL_TEXT);
}
