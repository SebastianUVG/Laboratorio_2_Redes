#include "transmission/TcpClient.h"

#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketHandle = SOCKET;
constexpr SocketHandle invalidSocket = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
constexpr SocketHandle invalidSocket = -1;
#endif

namespace {

void closeSocket(const SocketHandle socketHandle) {
#ifdef _WIN32
    closesocket(socketHandle);
#else
    close(socketHandle);
#endif
}

std::string socketError() {
#ifdef _WIN32
    return "código " + std::to_string(WSAGetLastError());
#else
    return std::strerror(errno);
#endif
}

class SocketGuard {
public:
    explicit SocketGuard(const SocketHandle handle) : handle_(handle) {}
    ~SocketGuard() {
        if (handle_ != invalidSocket) {
            closeSocket(handle_);
        }
    }
    SocketGuard(const SocketGuard&) = delete;
    SocketGuard& operator=(const SocketGuard&) = delete;

private:
    SocketHandle handle_;
};

#ifdef _WIN32
class WinsockGuard {
public:
    WinsockGuard() {
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            throw std::runtime_error("No se pudo inicializar Winsock");
        }
    }
    ~WinsockGuard() { WSACleanup(); }
    WinsockGuard(const WinsockGuard&) = delete;
    WinsockGuard& operator=(const WinsockGuard&) = delete;
};
#endif

void sendAll(const SocketHandle socketHandle, const std::string& data) {
    std::size_t total = 0;
    while (total < data.size()) {
        const std::size_t remaining = data.size() - total;
#ifdef _WIN32
        const int chunk = remaining > static_cast<std::size_t>(INT_MAX)
                              ? INT_MAX
                              : static_cast<int>(remaining);
        const int sent = ::send(socketHandle, data.data() + total, chunk, 0);
        if (sent == SOCKET_ERROR || sent == 0) {
#else
        const ssize_t sent = ::send(socketHandle, data.data() + total, remaining, 0);
        if (sent < 0 && errno == EINTR) {
            continue;
        }
        if (sent <= 0) {
#endif
            throw std::runtime_error("Error durante send(): " + socketError());
        }
        total += static_cast<std::size_t>(sent);
    }
}

}  // namespace

void TcpClient::send(const std::string& ipv4Address,
                     const std::uint16_t port,
                     const std::string& data) {
    if (ipv4Address.empty()) {
        throw std::invalid_argument("La dirección IP no puede estar vacía");
    }
    if (port == 0) {
        throw std::invalid_argument("El puerto debe estar entre 1 y 65535");
    }
    if (data.empty()) {
        throw std::invalid_argument("No se puede transmitir un paquete vacío");
    }

#ifdef _WIN32
    WinsockGuard winsock;
#endif
    const SocketHandle socketHandle = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (socketHandle == invalidSocket) {
        throw std::runtime_error("No se pudo crear el socket: " + socketError());
    }
    SocketGuard socketGuard(socketHandle);

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(port);
    const int parsed = inet_pton(AF_INET, ipv4Address.c_str(), &receiver.sin_addr);
    if (parsed != 1) {
        throw std::invalid_argument("La dirección IPv4 no es válida: " + ipv4Address);
    }

    if (::connect(socketHandle, reinterpret_cast<const sockaddr*>(&receiver),
                  static_cast<int>(sizeof(receiver))) != 0) {
        throw std::runtime_error("No se pudo conectar al receptor: " + socketError());
    }
    sendAll(socketHandle, data);
}
