#include "link/Fletcher.h"

#include "util/Bits.h"

#include <cstdint>
#include <stdexcept>

namespace {

constexpr std::uint64_t modulusFor(const std::size_t wordWidth) {
    return (1ULL << wordWidth) - 1ULL;
}

}  // namespace

Fletcher::Fletcher(const std::size_t wordWidth) : wordWidth_(wordWidth), id_(""), name_("") {
    if (wordWidth == 8) {
        id_ = "F8";
        name_ = "Fletcher-8";
    } else if (wordWidth == 16) {
        id_ = "F16";
        name_ = "Fletcher-16";
    } else if (wordWidth == 32) {
        id_ = "F32";
        name_ = "Fletcher-32";
    } else {
        throw std::invalid_argument("Fletcher solo admite bloques de 8, 16 o 32 bits");
    }
}

std::size_t Fletcher::wordWidth() const noexcept {
    return wordWidth_;
}

std::size_t Fletcher::paddingFor(const std::size_t dataBitCount, const std::size_t wordWidth) {
    if (wordWidth == 0) {
        throw std::invalid_argument("El ancho de palabra de Fletcher debe ser mayor que cero");
    }
    const std::size_t remainder = dataBitCount % wordWidth;
    return remainder == 0 ? 0 : wordWidth - remainder;
}

std::string Fletcher::checksum(const std::string& paddedBits, const std::size_t wordWidth) {
    requireBinary(paddedBits, "La entrada de Fletcher");
    if (paddedBits.size() % wordWidth != 0) {
        throw std::invalid_argument("Fletcher requiere un múltiplo del tamaño de bloque");
    }

    const std::uint64_t modulus = modulusFor(wordWidth);
    std::uint64_t sum1 = 0;
    std::uint64_t sum2 = 0;
    for (std::size_t offset = 0; offset < paddedBits.size(); offset += wordWidth) {
        const std::uint64_t word = bitsToUint(paddedBits, offset, wordWidth);
        sum1 = (sum1 + word) % modulus;
        sum2 = (sum2 + sum1) % modulus;
    }
    return uintToBits(sum2, wordWidth) + uintToBits(sum1, wordWidth);
}

std::string Fletcher::encode(const std::string& dataBits) const {
    requireBinary(dataBits, "La entrada de Fletcher");
    std::string padded = dataBits;
    padded.append(paddingFor(dataBits.size(), wordWidth_), '0');
    return padded + checksum(padded, wordWidth_);
}

const char* Fletcher::algorithmId() const noexcept {
    return id_;
}

const char* Fletcher::name() const noexcept {
    return name_;
}

std::size_t Fletcher::paddingBitCount(const std::size_t dataBitCount) const {
    return paddingFor(dataBitCount, wordWidth_);
}

std::size_t Fletcher::integrityBitCount(std::size_t) const {
    return 2 * wordWidth_;
}
