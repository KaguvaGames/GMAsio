// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <array>
#include <optional>
#include "core/GMExtWire.h"

namespace gm_consts
{
}


namespace gm_enums
{
    enum class AsioError : std::int32_t
    {
        Ok = 0,
        InvalidHandle = -1,
        InvalidArgument = -2,
        NotFound = -3,
        AccessDenied = -4,
        OpenFailed = -5,
        NotConnected = -6,
        WrongType = -7,
        BufferTooSmall = -8,
        Unsupported = -9,
        IoFailed = -10,
        Busy = -11
    };

    enum class AsioHandleType : std::int32_t
    {
        None = 0,
        Serial = 1,
        VirtualSerial = 2,
        TcpClient = 3,
        TcpListener = 4,
        Udp = 5,
        WsClient = 6,
        WsServer = 7
    };

    enum class AsioEventType : std::int32_t
    {
        Connected = 0,
        Data = 1,
        Accepted = 2,
        Closed = 3,
        Error = 4,
        PortAdded = 5,
        PortRemoved = 6
    };

    enum class AsioParity : std::int32_t
    {
        None = 0,
        Odd = 1,
        Even = 2
    };

    enum class AsioStopBits : std::int32_t
    {
        One = 0,
        OnePointFive = 1,
        Two = 2
    };

    enum class AsioFlowControl : std::int32_t
    {
        None = 0,
        Software = 1,
        Hardware = 2
    };

    enum class AsioPortType : std::int32_t
    {
        Unknown = 0,
        Native = 1,
        Usb = 2,
        Bluetooth = 3,
        Virtual = 4
    };

    enum class AsioPurge : std::int32_t
    {
        Input = 1,
        Output = 2,
        Both = 3
    };

}


namespace gm_structs
{
    struct AsioEvent;
    struct AsioSerialPortInfo;
    struct AsioSerialSettings;
    struct AsioSerialSignals;
    struct AsioInfo;
    struct AsioSocketOptions;
    struct AsioEndpoint;
    struct AsioResolveResult;

    struct AsioEvent
    {
        gm_enums::AsioEventType type;
        std::int32_t handle;
        std::int32_t peer;
        std::int32_t size;
        std::int32_t error;
        std::string message;
        std::string address;
        std::int32_t port;
        std::string name;
    };

    struct AsioSerialPortInfo
    {
        std::string name;
        std::string description;
        gm_enums::AsioPortType type;
        std::int32_t vid;
        std::int32_t pid;
        std::string serial_number;
        std::string manufacturer;
        std::string product;
        std::string hardware_id;
    };

    struct AsioSerialSettings
    {
        std::optional<std::int32_t> baud_rate;
        std::optional<std::int32_t> data_bits;
        std::optional<gm_enums::AsioParity> parity;
        std::optional<gm_enums::AsioStopBits> stop_bits;
        std::optional<gm_enums::AsioFlowControl> flow_control;
        std::optional<bool> dtr;
        std::optional<bool> rts;
    };

    struct AsioSerialSignals
    {
        bool cts;
        bool dsr;
        bool ri;
        bool cd;
    };

    struct AsioInfo
    {
        gm_enums::AsioHandleType type;
        std::string name;
        bool open;
        std::string remote_address;
        std::int32_t remote_port;
        std::int32_t local_port;
        std::int32_t available;
        double bytes_received;
        double bytes_sent;
        double send_queue;
        std::int32_t connections;
    };

    struct AsioSocketOptions
    {
        std::optional<std::string> address;
        std::optional<bool> reuse_address;
        std::optional<bool> broadcast;
        std::optional<bool> no_delay;
        std::optional<std::int32_t> max_message_size;
    };

    struct AsioEndpoint
    {
        std::string address;
        std::int32_t port;
    };

    struct AsioResolveResult
    {
        bool success;
        std::int32_t error;
        std::string message;
        std::string host;
        std::vector<std::string> addresses;
    };

}

namespace gm::wire::codec
{
    template<>
    inline void writeValue<gm_structs::AsioEvent>(gm::byteio::IByteWriter& _buf, const gm_structs::AsioEvent& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.type);
        gm::wire::codec::writeValue(_buf, obj.handle);
        gm::wire::codec::writeValue(_buf, obj.peer);
        gm::wire::codec::writeValue(_buf, obj.size);
        gm::wire::codec::writeValue(_buf, obj.error);
        gm::wire::codec::writeValue(_buf, obj.message);
        gm::wire::codec::writeValue(_buf, obj.address);
        gm::wire::codec::writeValue(_buf, obj.port);
        gm::wire::codec::writeValue(_buf, obj.name);
    }

    template<>
    inline gm_structs::AsioEvent readValue<gm_structs::AsioEvent>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AsioEvent obj;
        obj.type = gm::wire::codec::readValue<gm_enums::AsioEventType>(_buf);
        obj.handle = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.peer = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.size = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.error = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.message = gm::wire::codec::readValue<std::string>(_buf);
        obj.address = gm::wire::codec::readValue<std::string>(_buf);
        obj.port = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.name = gm::wire::codec::readValue<std::string>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AsioSerialPortInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::AsioSerialPortInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.name);
        gm::wire::codec::writeValue(_buf, obj.description);
        gm::wire::codec::writeValue(_buf, obj.type);
        gm::wire::codec::writeValue(_buf, obj.vid);
        gm::wire::codec::writeValue(_buf, obj.pid);
        gm::wire::codec::writeValue(_buf, obj.serial_number);
        gm::wire::codec::writeValue(_buf, obj.manufacturer);
        gm::wire::codec::writeValue(_buf, obj.product);
        gm::wire::codec::writeValue(_buf, obj.hardware_id);
    }

    template<>
    inline gm_structs::AsioSerialPortInfo readValue<gm_structs::AsioSerialPortInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AsioSerialPortInfo obj;
        obj.name = gm::wire::codec::readValue<std::string>(_buf);
        obj.description = gm::wire::codec::readValue<std::string>(_buf);
        obj.type = gm::wire::codec::readValue<gm_enums::AsioPortType>(_buf);
        obj.vid = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.pid = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.serial_number = gm::wire::codec::readValue<std::string>(_buf);
        obj.manufacturer = gm::wire::codec::readValue<std::string>(_buf);
        obj.product = gm::wire::codec::readValue<std::string>(_buf);
        obj.hardware_id = gm::wire::codec::readValue<std::string>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AsioSerialSettings>(gm::byteio::IByteWriter& _buf, const gm_structs::AsioSerialSettings& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.baud_rate);
        gm::wire::codec::writeValue(_buf, obj.data_bits);
        gm::wire::codec::writeValue(_buf, obj.parity);
        gm::wire::codec::writeValue(_buf, obj.stop_bits);
        gm::wire::codec::writeValue(_buf, obj.flow_control);
        gm::wire::codec::writeValue(_buf, obj.dtr);
        gm::wire::codec::writeValue(_buf, obj.rts);
    }

    template<>
    inline gm_structs::AsioSerialSettings readValue<gm_structs::AsioSerialSettings>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AsioSerialSettings obj;
        obj.baud_rate = gm::wire::codec::readOptional<std::int32_t>(_buf);
        obj.data_bits = gm::wire::codec::readOptional<std::int32_t>(_buf);
        obj.parity = gm::wire::codec::readOptional<gm_enums::AsioParity>(_buf);
        obj.stop_bits = gm::wire::codec::readOptional<gm_enums::AsioStopBits>(_buf);
        obj.flow_control = gm::wire::codec::readOptional<gm_enums::AsioFlowControl>(_buf);
        obj.dtr = gm::wire::codec::readOptional<bool>(_buf);
        obj.rts = gm::wire::codec::readOptional<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AsioSerialSignals>(gm::byteio::IByteWriter& _buf, const gm_structs::AsioSerialSignals& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.cts);
        gm::wire::codec::writeValue(_buf, obj.dsr);
        gm::wire::codec::writeValue(_buf, obj.ri);
        gm::wire::codec::writeValue(_buf, obj.cd);
    }

    template<>
    inline gm_structs::AsioSerialSignals readValue<gm_structs::AsioSerialSignals>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AsioSerialSignals obj;
        obj.cts = gm::wire::codec::readValue<bool>(_buf);
        obj.dsr = gm::wire::codec::readValue<bool>(_buf);
        obj.ri = gm::wire::codec::readValue<bool>(_buf);
        obj.cd = gm::wire::codec::readValue<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AsioInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::AsioInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.type);
        gm::wire::codec::writeValue(_buf, obj.name);
        gm::wire::codec::writeValue(_buf, obj.open);
        gm::wire::codec::writeValue(_buf, obj.remote_address);
        gm::wire::codec::writeValue(_buf, obj.remote_port);
        gm::wire::codec::writeValue(_buf, obj.local_port);
        gm::wire::codec::writeValue(_buf, obj.available);
        gm::wire::codec::writeValue(_buf, obj.bytes_received);
        gm::wire::codec::writeValue(_buf, obj.bytes_sent);
        gm::wire::codec::writeValue(_buf, obj.send_queue);
        gm::wire::codec::writeValue(_buf, obj.connections);
    }

    template<>
    inline gm_structs::AsioInfo readValue<gm_structs::AsioInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AsioInfo obj;
        obj.type = gm::wire::codec::readValue<gm_enums::AsioHandleType>(_buf);
        obj.name = gm::wire::codec::readValue<std::string>(_buf);
        obj.open = gm::wire::codec::readValue<bool>(_buf);
        obj.remote_address = gm::wire::codec::readValue<std::string>(_buf);
        obj.remote_port = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.local_port = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.available = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.bytes_received = gm::wire::codec::readValue<double>(_buf);
        obj.bytes_sent = gm::wire::codec::readValue<double>(_buf);
        obj.send_queue = gm::wire::codec::readValue<double>(_buf);
        obj.connections = gm::wire::codec::readValue<std::int32_t>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AsioSocketOptions>(gm::byteio::IByteWriter& _buf, const gm_structs::AsioSocketOptions& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.address);
        gm::wire::codec::writeValue(_buf, obj.reuse_address);
        gm::wire::codec::writeValue(_buf, obj.broadcast);
        gm::wire::codec::writeValue(_buf, obj.no_delay);
        gm::wire::codec::writeValue(_buf, obj.max_message_size);
    }

    template<>
    inline gm_structs::AsioSocketOptions readValue<gm_structs::AsioSocketOptions>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AsioSocketOptions obj;
        obj.address = gm::wire::codec::readOptional<std::string>(_buf);
        obj.reuse_address = gm::wire::codec::readOptional<bool>(_buf);
        obj.broadcast = gm::wire::codec::readOptional<bool>(_buf);
        obj.no_delay = gm::wire::codec::readOptional<bool>(_buf);
        obj.max_message_size = gm::wire::codec::readOptional<std::int32_t>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AsioEndpoint>(gm::byteio::IByteWriter& _buf, const gm_structs::AsioEndpoint& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.address);
        gm::wire::codec::writeValue(_buf, obj.port);
    }

    template<>
    inline gm_structs::AsioEndpoint readValue<gm_structs::AsioEndpoint>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AsioEndpoint obj;
        obj.address = gm::wire::codec::readValue<std::string>(_buf);
        obj.port = gm::wire::codec::readValue<std::int32_t>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AsioResolveResult>(gm::byteio::IByteWriter& _buf, const gm_structs::AsioResolveResult& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.success);
        gm::wire::codec::writeValue(_buf, obj.error);
        gm::wire::codec::writeValue(_buf, obj.message);
        gm::wire::codec::writeValue(_buf, obj.host);
        gm::wire::codec::writeValue(_buf, obj.addresses);
    }

    template<>
    inline gm_structs::AsioResolveResult readValue<gm_structs::AsioResolveResult>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AsioResolveResult obj;
        obj.success = gm::wire::codec::readValue<bool>(_buf);
        obj.error = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.message = gm::wire::codec::readValue<std::string>(_buf);
        obj.host = gm::wire::codec::readValue<std::string>(_buf);
        obj.addresses = gm::wire::codec::readVector<std::string>(_buf);
        return obj;
    }

}

namespace gm::wire::details
{
    template<>
    struct gm_struct_traits<gm_structs::AsioEvent>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 0;
    };

    template<>
    struct gm_struct_traits<gm_structs::AsioSerialPortInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 1;
    };

    template<>
    struct gm_struct_traits<gm_structs::AsioSerialSettings>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 2;
    };

    template<>
    struct gm_struct_traits<gm_structs::AsioSerialSignals>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 3;
    };

    template<>
    struct gm_struct_traits<gm_structs::AsioInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 4;
    };

    template<>
    struct gm_struct_traits<gm_structs::AsioSocketOptions>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 5;
    };

    template<>
    struct gm_struct_traits<gm_structs::AsioEndpoint>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 6;
    };

    template<>
    struct gm_struct_traits<gm_structs::AsioResolveResult>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 7;
    };

}

std::string asio_get_version();
std::string asio_last_error();
void asio_shutdown();
bool asio_is_valid(std::int32_t handle);
std::int32_t asio_get_type(std::int32_t handle);
gm_structs::AsioInfo asio_get_info(std::int32_t handle);
std::int32_t asio_close(std::int32_t handle);
std::int32_t asio_available(std::int32_t handle);
std::int32_t asio_read(std::int32_t handle, gm::wire::GMBuffer buffer, std::int32_t offset, std::int32_t size);
std::string asio_read_string(std::int32_t handle);
bool asio_has_line(std::int32_t handle, std::string_view delimiter);
std::string asio_read_line(std::int32_t handle, std::string_view delimiter);
std::int32_t asio_next_message_size(std::int32_t handle);
std::int32_t asio_write(std::int32_t handle, gm::wire::GMBuffer buffer, std::int32_t offset, std::int32_t size);
std::int32_t asio_write_string(std::int32_t handle, std::string_view text);
std::int32_t asio_broadcast_string(std::int32_t listener, std::string_view text);
std::int32_t asio_broadcast(std::int32_t listener, gm::wire::GMBuffer buffer, std::int32_t offset, std::int32_t size);
std::vector<gm_structs::AsioSerialPortInfo> asio_serial_list();
std::int32_t asio_serial_request(std::int32_t usb_vid, std::int32_t usb_pid, const gm::wire::GMFunction& callback);
std::int32_t asio_serial_watch(const gm::wire::GMFunction& callback);
std::int32_t asio_serial_unwatch();
std::int32_t asio_serial_open(std::string_view port, const std::optional<gm_structs::AsioSerialSettings>& settings, const gm::wire::GMFunction& callback);
std::int32_t asio_serial_configure(std::int32_t handle, const gm_structs::AsioSerialSettings& settings);
std::int32_t asio_serial_set_dtr(std::int32_t handle, bool state);
std::int32_t asio_serial_set_rts(std::int32_t handle, bool state);
std::int32_t asio_serial_send_break(std::int32_t handle, std::int32_t milliseconds);
std::optional<gm_structs::AsioSerialSignals> asio_serial_get_signals(std::int32_t handle);
std::int32_t asio_serial_purge(std::int32_t handle, gm_enums::AsioPurge which);
std::int32_t asio_serial_create_virtual(const gm::wire::GMFunction& callback);
std::int32_t asio_tcp_connect(std::string_view host, std::int32_t port, const gm::wire::GMFunction& callback);
std::int32_t asio_tcp_listen(std::int32_t port, const std::optional<gm_structs::AsioSocketOptions>& options, const gm::wire::GMFunction& callback);
std::int32_t asio_tcp_set_no_delay(std::int32_t handle, bool enabled);
std::int32_t asio_udp_open(std::int32_t port, const std::optional<gm_structs::AsioSocketOptions>& options, const gm::wire::GMFunction& callback);
std::int32_t asio_udp_send(std::int32_t handle, std::string_view host, std::int32_t port, gm::wire::GMBuffer buffer, std::int32_t offset, std::int32_t size);
std::int32_t asio_udp_send_string(std::int32_t handle, std::string_view host, std::int32_t port, std::string_view text);
std::optional<gm_structs::AsioEndpoint> asio_udp_last_sender(std::int32_t handle);
std::int32_t asio_udp_join_group(std::int32_t handle, std::string_view group);
std::int32_t asio_udp_leave_group(std::int32_t handle, std::string_view group);
std::int32_t asio_udp_set_multicast_loopback(std::int32_t handle, bool enabled);
std::int32_t asio_udp_set_multicast_ttl(std::int32_t handle, std::int32_t ttl);
std::int32_t asio_resolve(std::string_view host, const gm::wire::GMFunction& callback);
std::int32_t asio_ws_connect(std::string_view url, const gm::wire::GMFunction& callback);
std::int32_t asio_ws_listen(std::int32_t port, const std::optional<gm_structs::AsioSocketOptions>& options, const gm::wire::GMFunction& callback);
bool asio_ws_last_was_text(std::int32_t handle);
