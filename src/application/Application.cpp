#include "application/Application.h"

#include "link/Hamming.h"
#include "noise/Noise.h"
#include "presentation/Presentation.h"
#include "protocol/Protocol.h"
#include "transmission/TcpClient.h"

#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

std::string readNonEmpty(const std::string& prompt) {
    for (;;) {
        std::cout << prompt;
        std::string value;
        if (!std::getline(std::cin, value)) {
            throw std::runtime_error("La entrada estándar terminó inesperadamente");
        }
        if (!value.empty()) {
            return value;
        }
        std::cerr << "El valor no puede estar vacío.\n";
    }
}

double readProbability() {
    for (;;) {
        const std::string text = readNonEmpty("Probabilidad de error [0.0 - 1.0]: ");
        try {
            std::size_t used = 0;
            const double value = std::stod(text, &used);
            if (used == text.size() && value >= 0.0 && value <= 1.0) {
                return value;
            }
        } catch (const std::exception&) {
        }
        std::cerr << "Ingrese un número entre 0.0 y 1.0.\n";
    }
}

std::uint16_t readPort() {
    for (;;) {
        const std::string text = readNonEmpty("Puerto: ");
        try {
            std::size_t used = 0;
            const unsigned long value = std::stoul(text, &used);
            if (used == text.size() && value > 0 &&
                value <= std::numeric_limits<std::uint16_t>::max()) {
                return static_cast<std::uint16_t>(value);
            }
        } catch (const std::exception&) {
        }
        std::cerr << "Ingrese un puerto entre 1 y 65535.\n";
    }
}

std::unique_ptr<LinkAlgorithm> readAlgorithm() {
    for (;;) {
        std::cout << "\nAlgoritmo:\n1. Hamming\n2. Fletcher (no disponible)\n";
        const std::string option = readNonEmpty("Seleccione: ");
        if (option == "1") {
            return std::make_unique<Hamming>();
        }
        if (option == "2") {
            std::cerr << "Fletcher queda reservado para la integración del otro integrante.\n";
        } else {
            std::cerr << "Seleccione una opción válida.\n";
        }
    }
}

}  // namespace

int Application::run() const {
    try {
        std::cout << "=== EMISOR ===\n\n";
        const std::string message = readNonEmpty("Mensaje: ");
        const auto algorithm = readAlgorithm();
        const double probability = readProbability();
        const std::string ip = readNonEmpty("IP receptor (IPv4): ");
        const std::uint16_t port = readPort();

        const std::string dataBits = Presentation::encodeASCII(message);
        const std::string encodedFrame = algorithm->encode(dataBits);
        const NoiseResult noisy = Noise::apply(encodedFrame, probability);
        const std::string packet = Protocol::buildPacket(algorithm->type(), noisy.frame);

        std::cout << "\nMensaje original:\n" << message
                  << "\n\nASCII binario:\n" << dataBits
                  << "\n\nAlgoritmo:\n" << algorithm->name()
                  << "\n\nTrama antes del ruido:\n" << encodedFrame
                  << "\n\nTrama después del ruido:\n" << noisy.frame
                  << "\n\nBits de datos: " << dataBits.size()
                  << "\nBits transmitidos: " << encodedFrame.size()
                  << "\nBits de redundancia: " << encodedFrame.size() - dataBits.size()
                  << "\nBits modificados: " << noisy.bitsChanged
                  << "\n\nPaquete a transmitir:\n" << packet;

        TcpClient::send(ip, port, packet);
        std::cout << "Paquete transmitido correctamente.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
