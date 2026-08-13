#include "noise/Noise.h"

#include <cmath>
#include <random>
#include <stdexcept>

NoiseResult Noise::apply(const std::string& frame,
                         const double probability,
                         const std::optional<std::uint64_t> seed) {
    if (frame.empty()) {
        throw std::invalid_argument("No se puede aplicar ruido a una trama vacía");
    }
    if (!std::isfinite(probability) || probability < 0.0 || probability > 1.0) {
        throw std::invalid_argument("La probabilidad debe estar entre 0.0 y 1.0");
    }
    for (const char bit : frame) {
        if (bit != '0' && bit != '1') {
            throw std::invalid_argument("La trama sometida a ruido debe ser binaria");
        }
    }

    std::mt19937_64 generator(seed ? *seed : std::random_device{}());
    std::bernoulli_distribution flip(probability);
    NoiseResult result{frame, 0};
    for (char& bit : result.frame) {
        if (flip(generator)) {
            bit = bit == '0' ? '1' : '0';
            ++result.bitsChanged;
        }
    }
    return result;
}
