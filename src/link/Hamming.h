#pragma once

#include "link/LinkAlgorithm.h"

#include <cstddef>
#include <string>

class Hamming final : public LinkAlgorithm {
public:
    std::string encode(const std::string& dataBits) const override;
    const char* algorithmId() const noexcept override;
    const char* name() const noexcept override;
    std::size_t paddingBitCount(std::size_t dataBitCount) const override;
    std::size_t integrityBitCount(std::size_t dataBitCount) const override;

    static std::size_t requiredParityBits(std::size_t dataBitCount);
};
