#pragma once

#include <cstdint>
#include <string>

class TcpClient {
public:
    static void send(const std::string& ipv4Address,
                     std::uint16_t port,
                     const std::string& data);
};
