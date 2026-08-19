#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

struct NoiseResult {
    std::string frame;
    std::size_t bitsChanged;
};

class Noise {
public:
    static NoiseResult apply(const std::string& frame,
                             double probability,
                             std::optional<std::uint64_t> seed = std::nullopt);
    static NoiseResult flipAt(const std::string& frame, std::size_t index);
};
