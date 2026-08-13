#include "presentation/Presentation.h"

#include <stdexcept>

std::string Presentation::encodeASCII(const std::string& message) {
    if (message.empty()) {
        throw std::invalid_argument("El mensaje no puede estar vacío");
    }

    std::string bits;
    bits.reserve(message.size() * 8);
    for (const unsigned char character : message) {
        for (int bit = 7; bit >= 0; --bit) {
            bits.push_back(((character >> bit) & 1U) != 0U ? '1' : '0');
        }
    }
    return bits;
}
