// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include "core/GMExtUtils.h"

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMAsio_invocation_handler(char* __ret_buffer, double __ret_buffer_length);

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMAsio_queue_buffer(char* __arg_buffer, double __arg_buffer_length);

GMEXPORT char* __EXT_NATIVE__asio_get_version();
GMEXPORT char* __EXT_NATIVE__asio_last_error();
GMEXPORT double __EXT_NATIVE__asio_shutdown();
GMEXPORT double __EXT_NATIVE__asio_is_valid(double handle);
GMEXPORT double __EXT_NATIVE__asio_get_type(double handle);
GMEXPORT double __EXT_NATIVE__asio_get_info(double handle, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_close(double handle);
GMEXPORT double __EXT_NATIVE__asio_available(double handle);
GMEXPORT double __EXT_NATIVE__asio_read(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT char* __EXT_NATIVE__asio_read_string(double handle);
GMEXPORT double __EXT_NATIVE__asio_has_line(double handle, char* delimiter);
GMEXPORT char* __EXT_NATIVE__asio_read_line(double handle, char* delimiter);
GMEXPORT double __EXT_NATIVE__asio_next_message_size(double handle);
GMEXPORT double __EXT_NATIVE__asio_write(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_write_string(double handle, char* text);
GMEXPORT double __EXT_NATIVE__asio_broadcast_string(double listener, char* text);
GMEXPORT double __EXT_NATIVE__asio_broadcast(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_serial_list(char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_serial_request(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_serial_watch(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_serial_unwatch();
GMEXPORT double __EXT_NATIVE__asio_serial_open(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_serial_configure(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_serial_set_dtr(double handle, double state);
GMEXPORT double __EXT_NATIVE__asio_serial_set_rts(double handle, double state);
GMEXPORT double __EXT_NATIVE__asio_serial_send_break(double handle, double milliseconds);
GMEXPORT double __EXT_NATIVE__asio_serial_get_signals(double handle, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_serial_purge(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_serial_create_virtual(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_tcp_connect(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_tcp_listen(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_tcp_set_no_delay(double handle, double enabled);
GMEXPORT double __EXT_NATIVE__asio_udp_open(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_udp_send(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_udp_send_string(double handle, char* host, double port, char* text);
GMEXPORT double __EXT_NATIVE__asio_udp_last_sender(double handle, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_udp_join_group(double handle, char* group);
GMEXPORT double __EXT_NATIVE__asio_udp_leave_group(double handle, char* group);
GMEXPORT double __EXT_NATIVE__asio_udp_set_multicast_loopback(double handle, double enabled);
GMEXPORT double __EXT_NATIVE__asio_udp_set_multicast_ttl(double handle, double ttl);
GMEXPORT double __EXT_NATIVE__asio_resolve(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_ws_connect(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_ws_listen(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__asio_ws_last_was_text(double handle);

