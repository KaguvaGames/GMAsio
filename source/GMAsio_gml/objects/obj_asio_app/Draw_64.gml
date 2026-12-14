var _w = display_get_gui_width(), _h = display_get_gui_height();
draw_set_colour(c_black);
draw_set_alpha(0.6);
draw_rectangle(0, _h - 30, _w, _h, false);
draw_set_alpha(1);
var _phone = os_type == os_ios || os_type == os_android;   // no Esc key there: tap the line
asio_ui_text(12, _h - 25, global.asio_version + (_phone ? (room == rm_asio_menu ? "" : "   |   TAP HERE: back to the menu") : "   |   Esc: back"), ASIO_COL_DIM);
if (_phone && room != rm_asio_menu && mouse_check_button_pressed(mb_left) && point_in_rectangle(device_mouse_x_to_gui(0), device_mouse_y_to_gui(0), 0, _h - 44, 420, _h)) room_goto(rm_asio_menu);
if (global.asio_msg != "") asio_ui_text(_w - 12, _h - 25, global.asio_msg, ASIO_COL_ERR, fa_right);
if (autotest) asio_ui_text(_w / 2, _h - 25, "AUTOTEST  pass " + string(global.at.pass) + "  fail " + string(global.at.fail), ASIO_COL_ACCENT, fa_center);
