#pragma once

#include <cstddef>
#include <string>

class Protocol {
public:
    static std::string buildPacket(const std::string& algorithm,
                                   std::size_t dataBits,
                                   const std::string& frame);
};
