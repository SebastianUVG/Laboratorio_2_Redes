#pragma once

#include "link/LinkAlgorithm.h"

#include <cstddef>
#include <string>

class Hamming final : public LinkAlgorithm {
public:
    std::string encode(const std::string& dataBits) const override;
    char type() const noexcept override;
    const char* name() const noexcept override;

    static std::size_t requiredParityBits(std::size_t dataBitCount);
};
