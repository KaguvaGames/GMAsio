asio_serial_unwatch();
if (st.port > 0 && asio_is_valid(st.port)) asio_close(st.port);
if (st.device > 0 && asio_is_valid(st.device)) asio_close(st.device);
