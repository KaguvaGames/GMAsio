if (keyboard_check_pressed(vk_escape))
{
    if (room != rm_asio_menu) room_goto(rm_asio_menu);
    else game_end();
}
if (autotest) asio_autotest_step();
