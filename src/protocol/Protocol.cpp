#include "protocol/Protocol.h"

#include "link/Factory.h"
#include "util/Bits.h"

#include <stdexcept>

std::string Protocol::buildPacket(const std::string& algorithm,
                                  const std::size_t dataBits,
                                  const std::string& frame) {
    if (!isKnownAlgorithmId(algorithm)) {
        throw std::invalid_argument("Tipo de algoritmo no reconocido por el protocolo");
    }
    if (dataBits == 0 || dataBits % 8 != 0) {
        throw std::invalid_argument("DATA_BITS debe ser un múltiplo de 8 mayor que cero");
    }
    requireBinary(frame, "La trama del protocolo");

    const auto encoder = createLinkAlgorithm(algorithm);
    const std::size_t expected = dataBits + encoder->paddingBitCount(dataBits) +
                                 encoder->integrityBitCount(dataBits);
    if (frame.size() != expected) {
        throw std::invalid_argument("FRAME_BITS no es compatible con el algoritmo declarado");
    }

    return algorithm + '|' + std::to_string(dataBits) + '|' + std::to_string(frame.size()) + '|' +
           frame + '\n';
}
