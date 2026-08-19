#include "link/Hamming.h"

#include <limits>
#include <stdexcept>

namespace {

bool isPowerOfTwo(std::size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}

void validateBits(const std::string& bits) {
    if (bits.empty()) {
        throw std::invalid_argument("Hamming requiere al menos un bit de datos");
    }
    for (const char bit : bits) {
        if (bit != '0' && bit != '1') {
            throw std::invalid_argument("La entrada de Hamming debe ser binaria");
        }
    }
}

}  // namespace

std::size_t Hamming::requiredParityBits(const std::size_t dataBitCount) {
    if (dataBitCount == 0) {
        throw std::invalid_argument("La cantidad de bits debe ser mayor que cero");
    }

    std::size_t parityBits = 0;
    std::size_t capacity = 1;
    for (;;) {
        if (dataBitCount <= std::numeric_limits<std::size_t>::max() - parityBits - 1 &&
            capacity >= dataBitCount + parityBits + 1) {
            break;
        }
        if (capacity > std::numeric_limits<std::size_t>::max() / 2) {
            throw std::length_error("La trama es demasiado grande para codificarla");
        }
        capacity *= 2;
        ++parityBits;
    }
    return parityBits;
}

std::string Hamming::encode(const std::string& dataBits) const {
    validateBits(dataBits);
    const std::size_t parityCount = requiredParityBits(dataBits.size());
    if (dataBits.size() > std::numeric_limits<std::size_t>::max() - parityCount) {
        throw std::length_error("La trama es demasiado grande para codificarla");
    }

    const std::size_t frameSize = dataBits.size() + parityCount;
    std::string frame(frameSize, '0');
    std::size_t dataIndex = 0;

    // frame[0] representa la posición conceptual 1. Los datos mantienen su orden.
    for (std::size_t position = 1; position <= frameSize; ++position) {
        if (!isPowerOfTwo(position)) {
            frame[position - 1] = dataBits[dataIndex++];
        }
    }

    // Cada grupo, incluido su bit de paridad, debe tener una cantidad par de unos.
    for (std::size_t parityPosition = 1; parityPosition <= frameSize;) {
        unsigned parity = 0;
        for (std::size_t position = 1; position <= frameSize; ++position) {
            if ((position & parityPosition) != 0) {
                parity ^= static_cast<unsigned>(frame[position - 1] - '0');
            }
        }
        frame[parityPosition - 1] = parity == 0 ? '0' : '1';

        if (parityPosition > frameSize / 2) {
            break;
        }
        parityPosition *= 2;
    }
    return frame;
}

const char* Hamming::algorithmId() const noexcept {
    return "H";
}

const char* Hamming::name() const noexcept {
    return "Hamming";
}

std::size_t Hamming::paddingBitCount(std::size_t) const {
    return 0;
}

std::size_t Hamming::integrityBitCount(const std::size_t dataBitCount) const {
    return requiredParityBits(dataBitCount);
}
