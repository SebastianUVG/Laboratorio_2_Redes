#pragma once

#include <cstddef>
#include <string>

class LinkAlgorithm {
public:
    virtual ~LinkAlgorithm() = default;
    virtual std::string encode(const std::string& dataBits) const = 0;
    virtual const char* algorithmId() const noexcept = 0;
    virtual const char* name() const noexcept = 0;
    virtual std::size_t paddingBitCount(std::size_t dataBitCount) const = 0;
    virtual std::size_t integrityBitCount(std::size_t dataBitCount) const = 0;
};
