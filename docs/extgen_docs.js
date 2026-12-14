/**
 * @function_partial asio_get_version
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial asio_last_error
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial asio_shutdown
 * @function_end
 */

/**
 * @function_partial asio_is_valid
 * @param {Real} handle
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial asio_get_type
 * @param {Real} handle
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_get_info
 * @param {Real} handle
 * @returns {Struct.AsioInfo}
 * @function_end
 */

/**
 * @function_partial asio_close
 * @param {Real} handle
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_available
 * @param {Real} handle
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_read
 * @param {Real} handle
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} size
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_read_string
 * @param {Real} handle
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial asio_has_line
 * @param {Real} handle
 * @param {String} delimiter
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial asio_read_line
 * @param {Real} handle
 * @param {String} delimiter
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial asio_next_message_size
 * @param {Real} handle
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_write
 * @param {Real} handle
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} size
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_write_string
 * @param {Real} handle
 * @param {String} text
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_broadcast_string
 * @param {Real} listener
 * @param {String} text
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_broadcast
 * @param {Real} listener
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} size
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_list
 * @returns {Array[Struct.AsioSerialPortInfo]}
 * @function_end
 */

/**
 * @function_partial asio_serial_request
 * @param {Real} usb_vid
 * @param {Real} usb_pid
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_watch
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_unwatch
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_open
 * @param {String} port
 * @param {Struct.AsioSerialSettings} [settings]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_configure
 * @param {Real} handle
 * @param {Struct.AsioSerialSettings} settings
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_set_dtr
 * @param {Real} handle
 * @param {Bool} state
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_set_rts
 * @param {Real} handle
 * @param {Bool} state
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_send_break
 * @param {Real} handle
 * @param {Real} milliseconds
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_get_signals
 * @param {Real} handle
 * @returns {Struct.AsioSerialSignals}
 * @function_end
 */

/**
 * @function_partial asio_serial_purge
 * @param {Real} handle
 * @param {Enum.AsioPurge} which
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_serial_create_virtual
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_tcp_connect
 * @param {String} host
 * @param {Real} port
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_tcp_listen
 * @param {Real} port
 * @param {Struct.AsioSocketOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_tcp_set_no_delay
 * @param {Real} handle
 * @param {Bool} enabled
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_udp_open
 * @param {Real} port
 * @param {Struct.AsioSocketOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_udp_send
 * @param {Real} handle
 * @param {String} host
 * @param {Real} port
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} size
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_udp_send_string
 * @param {Real} handle
 * @param {String} host
 * @param {Real} port
 * @param {String} text
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_udp_last_sender
 * @param {Real} handle
 * @returns {Struct.AsioEndpoint}
 * @function_end
 */

/**
 * @function_partial asio_udp_join_group
 * @param {Real} handle
 * @param {String} group
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_udp_leave_group
 * @param {Real} handle
 * @param {String} group
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_udp_set_multicast_loopback
 * @param {Real} handle
 * @param {Bool} enabled
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_udp_set_multicast_ttl
 * @param {Real} handle
 * @param {Real} ttl
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_resolve
 * @param {String} host
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_ws_connect
 * @param {String} url
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_ws_listen
 * @param {Real} port
 * @param {Struct.AsioSocketOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial asio_ws_last_was_text
 * @param {Real} handle
 * @returns {Bool}
 * @function_end
 */

/**
 * @struct_partial AsioEvent
 * @member {Enum.AsioEventType} type
 * @member {Real} handle
 * @member {Real} peer
 * @member {Real} size
 * @member {Real} error
 * @member {String} message
 * @member {String} address
 * @member {Real} port
 * @member {String} name
 * @struct_end
 */

/**
 * @struct_partial AsioSerialPortInfo
 * @member {String} name
 * @member {String} description
 * @member {Enum.AsioPortType} type
 * @member {Real} vid
 * @member {Real} pid
 * @member {String} serial_number
 * @member {String} manufacturer
 * @member {String} product
 * @member {String} hardware_id
 * @struct_end
 */

/**
 * @struct_partial AsioSerialSettings
 * @member {Real} [baud_rate]
 * @member {Real} [data_bits]
 * @member {Enum.AsioParity} [parity]
 * @member {Enum.AsioStopBits} [stop_bits]
 * @member {Enum.AsioFlowControl} [flow_control]
 * @member {Bool} [dtr]
 * @member {Bool} [rts]
 * @struct_end
 */

/**
 * @struct_partial AsioSerialSignals
 * @member {Bool} cts
 * @member {Bool} dsr
 * @member {Bool} ri
 * @member {Bool} cd
 * @struct_end
 */

/**
 * @struct_partial AsioInfo
 * @member {Enum.AsioHandleType} type
 * @member {String} name
 * @member {Bool} open
 * @member {String} remote_address
 * @member {Real} remote_port
 * @member {Real} local_port
 * @member {Real} available
 * @member {Real} bytes_received
 * @member {Real} bytes_sent
 * @member {Real} send_queue
 * @member {Real} connections
 * @struct_end
 */

/**
 * @struct_partial AsioSocketOptions
 * @member {String} [address]
 * @member {Bool} [reuse_address]
 * @member {Bool} [broadcast]
 * @member {Bool} [no_delay]
 * @member {Real} [max_message_size]
 * @struct_end
 */

/**
 * @struct_partial AsioEndpoint
 * @member {String} address
 * @member {Real} port
 * @struct_end
 */

/**
 * @struct_partial AsioResolveResult
 * @member {Bool} success
 * @member {Real} error
 * @member {String} message
 * @member {String} host
 * @member {Array[String]} addresses
 * @struct_end
 */

/**
 * @enum_partial AsioError
 * @member Ok
 * @member InvalidHandle
 * @member InvalidArgument
 * @member NotFound
 * @member AccessDenied
 * @member OpenFailed
 * @member NotConnected
 * @member WrongType
 * @member BufferTooSmall
 * @member Unsupported
 * @member IoFailed
 * @member Busy
 * @enum_end
 */

/**
 * @enum_partial AsioHandleType
 * @member None
 * @member Serial
 * @member VirtualSerial
 * @member TcpClient
 * @member TcpListener
 * @member Udp
 * @member WsClient
 * @member WsServer
 * @enum_end
 */

/**
 * @enum_partial AsioEventType
 * @member Connected
 * @member Data
 * @member Accepted
 * @member Closed
 * @member Error
 * @member PortAdded
 * @member PortRemoved
 * @enum_end
 */

/**
 * @enum_partial AsioParity
 * @member None
 * @member Odd
 * @member Even
 * @enum_end
 */

/**
 * @enum_partial AsioStopBits
 * @member One
 * @member OnePointFive
 * @member Two
 * @enum_end
 */

/**
 * @enum_partial AsioFlowControl
 * @member None
 * @member Software
 * @member Hardware
 * @enum_end
 */

/**
 * @enum_partial AsioPortType
 * @member Unknown
 * @member Native
 * @member Usb
 * @member Bluetooth
 * @member Virtual
 * @enum_end
 */

/**
 * @enum_partial AsioPurge
 * @member Input
 * @member Output
 * @member Both
 * @enum_end
 */

