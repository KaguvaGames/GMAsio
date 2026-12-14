demos = [
    { name: "Serial ports",  info: "List ports (USB VID/PID), hot-plug, open, terminal, DTR/RTS, a virtual device", rm: rm_asio_serial },
    { name: "TCP",           info: "An echo server and a client on this machine",                                     rm: rm_asio_tcp },
    { name: "UDP",           info: "LAN discovery with broadcast and multicast",                                      rm: rm_asio_udp },
    { name: "WebSocket",     info: "A WebSocket server (browsers can join) and a client",                             rm: rm_asio_ws },
    { name: "DNS",           info: "Look up host names",                                                              rm: rm_asio_dns },
];
