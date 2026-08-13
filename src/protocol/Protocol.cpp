#include "protocol/Protocol.h"

#include <stdexcept>

std::string Protocol::buildPacket(const char type, const std::string& frame) {
    if (type != 'H' && type != 'F') {
        throw std::invalid_argument("Tipo de algoritmo no reconocido por el protocolo");
    }
    if (frame.empty()) {
        throw std::invalid_argument("El protocolo no admite tramas vacías");
    }
    for (const char bit : frame) {
        if (bit != '0' && bit != '1') {
            throw std::invalid_argument("La trama del protocolo debe ser binaria");
        }
    }
    return std::string(1, type) + '|' + std::to_string(frame.size()) + '|' + frame + '\n';
}
