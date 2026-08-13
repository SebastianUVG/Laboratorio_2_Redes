#pragma once

#include <string>

class LinkAlgorithm {
public:
    virtual ~LinkAlgorithm() = default;
    virtual std::string encode(const std::string& dataBits) const = 0;
    virtual char type() const noexcept = 0;
    virtual const char* name() const noexcept = 0;
};
