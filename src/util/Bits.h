#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>

inline bool isBinary(const std::string& bits) {
    for (const char bit : bits) {
        if (bit != '0' && bit != '1') {
            return false;
        }
    }
    return true;
}

inline void requireBinary(const std::string& bits, const char* what) {
    if (bits.empty()) {
        throw std::invalid_argument(std::string(what) + " no puede estar vacío");
    }
    if (!isBinary(bits)) {
        throw std::invalid_argument(std::string(what) + " debe ser binario");
    }
}

inline std::uint64_t bitsToUint(const std::string& bits,
                               const std::size_t offset,
                               const std::size_t width) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < width; ++i) {
        value = (value << 1U) | static_cast<std::uint64_t>(bits[offset + i] - '0');
    }
    return value;
}

inline std::string uintToBits(const std::uint64_t value, const std::size_t width) {
    std::string bits(width, '0');
    for (std::size_t i = 0; i < width; ++i) {
        const std::uint64_t mask = 1ULL << (width - 1U - i);
        if ((value & mask) != 0U) {
            bits[i] = '1';
        }
    }
    return bits;
}
