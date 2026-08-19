#pragma once

#include "link/LinkAlgorithm.h"

#include <cstddef>
#include <string>

class Fletcher final : public LinkAlgorithm {
public:
    explicit Fletcher(std::size_t wordWidth);

    std::string encode(const std::string& dataBits) const override;
    const char* algorithmId() const noexcept override;
    const char* name() const noexcept override;
    std::size_t paddingBitCount(std::size_t dataBitCount) const override;
    std::size_t integrityBitCount(std::size_t dataBitCount) const override;

    std::size_t wordWidth() const noexcept;
    static std::size_t paddingFor(std::size_t dataBitCount, std::size_t wordWidth);
    static std::string checksum(const std::string& paddedBits, std::size_t wordWidth);

private:
    std::size_t wordWidth_;
    const char* id_;
    const char* name_;
};
