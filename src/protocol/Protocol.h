#pragma once

#include <string>

class Protocol {
public:
    static std::string buildPacket(char type, const std::string& frame);
};
