if (asio_is_valid(st.client)) asio_close(st.client);
if (asio_is_valid(st.server)) asio_close(st.server);   // also closes the connections it accepted
