var _s = st;
asio_ui_panel(20, 20, 1240, 640, "WebSocket server on port " + string(_s.port) + "   (browser: new WebSocket(\"ws://localhost:" + string(_s.port) + "/\"))");
asio_log_draw(_s.log, 32, 50);
if (_s.server > 0) asio_ui_text(1240, 50, "connections: " + string(asio_get_info(_s.server).connections), ASIO_COL_DIM, fa_right);
var _line = asio_ui_input(32, 580, 1000, "Type and press Enter: the client sends it, the server relays it to everyone", _s.input);
if (!is_undefined(_line) && asio_is_valid(_s.client)) asio_write_string(_s.client, _line);
