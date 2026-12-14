// ##### extgen :: Auto-generated file do not edit!! #####

#include "GMAsioInternal_native.h"
#include "GMAsioInternal_exports.h"

using namespace gm_structs;
using namespace gm::wire::codec;

static gm::runtime::DispatchQueue __dispatch_queue;

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMAsio_invocation_handler(char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferWriter __bw{ __ret_buffer, static_cast<size_t>(__ret_buffer_length) };
    return __dispatch_queue.fetch(__bw);
}

static std::queue<gm::wire::GMBuffer> __buffer_queue;

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMAsio_queue_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::wire::GMBuffer __buff{__arg_buffer, static_cast<uint64_t>(__arg_buffer_length)};
    __buffer_queue.push(__buff);

    return 1.0;
}

GMEXPORT char* __EXT_NATIVE__asio_get_version()
{
    static std::string __result;
    __result = asio_get_version();
    return (char*)__result.c_str();
}

GMEXPORT char* __EXT_NATIVE__asio_last_error()
{
    static std::string __result;
    __result = asio_last_error();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__asio_shutdown()
{
    asio_shutdown();
    return 0;
}

GMEXPORT double __EXT_NATIVE__asio_is_valid(double handle)
{
    auto&& __result = asio_is_valid(static_cast<std::int32_t>(handle));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_get_type(double handle)
{
    auto&& __result = asio_get_type(static_cast<std::int32_t>(handle));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_get_info(double handle, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = asio_get_info(static_cast<std::int32_t>(handle));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct AsioInfo
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__asio_close(double handle)
{
    auto&& __result = asio_close(static_cast<std::int32_t>(handle));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_available(double handle)
{
    auto&& __result = asio_available(static_cast<std::int32_t>(handle));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_read(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: handle, type: Int32
    std::int32_t handle = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: size, type: Int32
    std::int32_t size = gm::wire::codec::readValue<std::int32_t>(__br);

    auto&& __result = asio_read(handle, buffer, offset, size);
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__asio_read_string(double handle)
{
    static std::string __result;
    __result = asio_read_string(static_cast<std::int32_t>(handle));
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__asio_has_line(double handle, char* delimiter)
{
    auto&& __result = asio_has_line(static_cast<std::int32_t>(handle), delimiter);
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__asio_read_line(double handle, char* delimiter)
{
    static std::string __result;
    __result = asio_read_line(static_cast<std::int32_t>(handle), delimiter);
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__asio_next_message_size(double handle)
{
    auto&& __result = asio_next_message_size(static_cast<std::int32_t>(handle));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_write(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: handle, type: Int32
    std::int32_t handle = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: size, type: Int32
    std::int32_t size = gm::wire::codec::readValue<std::int32_t>(__br);

    auto&& __result = asio_write(handle, buffer, offset, size);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_write_string(double handle, char* text)
{
    auto&& __result = asio_write_string(static_cast<std::int32_t>(handle), text);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_broadcast_string(double listener, char* text)
{
    auto&& __result = asio_broadcast_string(static_cast<std::int32_t>(listener), text);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_broadcast(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: listener, type: Int32
    std::int32_t listener = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: size, type: Int32
    std::int32_t size = gm::wire::codec::readValue<std::int32_t>(__br);

    auto&& __result = asio_broadcast(listener, buffer, offset, size);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_list(char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = asio_serial_list();
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct AsioSerialPortInfo[]
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__asio_serial_request(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: usb_vid, type: Int32
    std::int32_t usb_vid = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: usb_pid, type: Int32
    std::int32_t usb_pid = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_serial_request(usb_vid, usb_pid, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_watch(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_serial_watch(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_unwatch()
{
    auto&& __result = asio_serial_unwatch();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_open(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: port, type: String
    std::string_view port = gm::wire::codec::readValue<std::string_view>(__br);

    // field: settings, type: optional<struct AsioSerialSettings>
    std::optional<gm_structs::AsioSerialSettings> settings = gm::wire::codec::readOptional<gm_structs::AsioSerialSettings>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_serial_open(port, settings, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_configure(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: handle, type: Int32
    std::int32_t handle = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: settings, type: struct AsioSerialSettings
    gm_structs::AsioSerialSettings settings = gm::wire::codec::readValue<gm_structs::AsioSerialSettings>(__br);

    auto&& __result = asio_serial_configure(handle, settings);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_set_dtr(double handle, double state)
{
    auto&& __result = asio_serial_set_dtr(static_cast<std::int32_t>(handle), static_cast<bool>(state));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_set_rts(double handle, double state)
{
    auto&& __result = asio_serial_set_rts(static_cast<std::int32_t>(handle), static_cast<bool>(state));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_send_break(double handle, double milliseconds)
{
    auto&& __result = asio_serial_send_break(static_cast<std::int32_t>(handle), static_cast<std::int32_t>(milliseconds));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_get_signals(double handle, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = asio_serial_get_signals(static_cast<std::int32_t>(handle));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct AsioSerialSignals>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__asio_serial_purge(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: handle, type: Int32
    std::int32_t handle = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: which, type: enum AsioPurge
    gm_enums::AsioPurge which = gm::wire::codec::readValue<gm_enums::AsioPurge>(__br);

    auto&& __result = asio_serial_purge(handle, which);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_serial_create_virtual(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_serial_create_virtual(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_tcp_connect(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: host, type: String
    std::string_view host = gm::wire::codec::readValue<std::string_view>(__br);

    // field: port, type: Int32
    std::int32_t port = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_tcp_connect(host, port, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_tcp_listen(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: port, type: Int32
    std::int32_t port = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: options, type: optional<struct AsioSocketOptions>
    std::optional<gm_structs::AsioSocketOptions> options = gm::wire::codec::readOptional<gm_structs::AsioSocketOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_tcp_listen(port, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_tcp_set_no_delay(double handle, double enabled)
{
    auto&& __result = asio_tcp_set_no_delay(static_cast<std::int32_t>(handle), static_cast<bool>(enabled));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_udp_open(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: port, type: Int32
    std::int32_t port = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: options, type: optional<struct AsioSocketOptions>
    std::optional<gm_structs::AsioSocketOptions> options = gm::wire::codec::readOptional<gm_structs::AsioSocketOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_udp_open(port, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_udp_send(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: handle, type: Int32
    std::int32_t handle = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: host, type: String
    std::string_view host = gm::wire::codec::readValue<std::string_view>(__br);

    // field: port, type: Int32
    std::int32_t port = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: size, type: Int32
    std::int32_t size = gm::wire::codec::readValue<std::int32_t>(__br);

    auto&& __result = asio_udp_send(handle, host, port, buffer, offset, size);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_udp_send_string(double handle, char* host, double port, char* text)
{
    auto&& __result = asio_udp_send_string(static_cast<std::int32_t>(handle), host, static_cast<std::int32_t>(port), text);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_udp_last_sender(double handle, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = asio_udp_last_sender(static_cast<std::int32_t>(handle));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct AsioEndpoint>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__asio_udp_join_group(double handle, char* group)
{
    auto&& __result = asio_udp_join_group(static_cast<std::int32_t>(handle), group);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_udp_leave_group(double handle, char* group)
{
    auto&& __result = asio_udp_leave_group(static_cast<std::int32_t>(handle), group);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_udp_set_multicast_loopback(double handle, double enabled)
{
    auto&& __result = asio_udp_set_multicast_loopback(static_cast<std::int32_t>(handle), static_cast<bool>(enabled));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_udp_set_multicast_ttl(double handle, double ttl)
{
    auto&& __result = asio_udp_set_multicast_ttl(static_cast<std::int32_t>(handle), static_cast<std::int32_t>(ttl));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_resolve(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: host, type: String
    std::string_view host = gm::wire::codec::readValue<std::string_view>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_resolve(host, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_ws_connect(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: url, type: String
    std::string_view url = gm::wire::codec::readValue<std::string_view>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_ws_connect(url, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_ws_listen(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: port, type: Int32
    std::int32_t port = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: options, type: optional<struct AsioSocketOptions>
    std::optional<gm_structs::AsioSocketOptions> options = gm::wire::codec::readOptional<gm_structs::AsioSocketOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = asio_ws_listen(port, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__asio_ws_last_was_text(double handle)
{
    auto&& __result = asio_ws_last_was_text(static_cast<std::int32_t>(handle));
    return static_cast<double>(__result);
}

