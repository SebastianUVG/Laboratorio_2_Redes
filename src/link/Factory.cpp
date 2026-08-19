#include "link/Factory.h"

#include "link/Fletcher.h"
#include "link/Hamming.h"

#include <stdexcept>

bool isKnownAlgorithmId(const std::string& algorithmId) {
    return algorithmId == "H" || algorithmId == "F8" || algorithmId == "F16" ||
           algorithmId == "F32";
}

std::unique_ptr<LinkAlgorithm> createLinkAlgorithm(const std::string& algorithmId) {
    if (algorithmId == "H") {
        return std::make_unique<Hamming>();
    }
    if (algorithmId == "F8") {
        return std::make_unique<Fletcher>(8);
    }
    if (algorithmId == "F16") {
        return std::make_unique<Fletcher>(16);
    }
    if (algorithmId == "F32") {
        return std::make_unique<Fletcher>(32);
    }
    throw std::invalid_argument("Algoritmo no reconocido: " + algorithmId);
}
