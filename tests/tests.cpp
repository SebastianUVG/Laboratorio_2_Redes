#include "link/Hamming.h"
#include "noise/Noise.h"
#include "presentation/Presentation.h"
#include "protocol/Protocol.h"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

int failures = 0;

void require(const bool condition, const std::string& description) {
    if (!condition) {
        ++failures;
        std::cerr << "FALLO: " << description << '\n';
    }
}

void expectInvalidArgument(const std::function<void()>& action,
                           const std::string& description) {
    try {
        action();
        require(false, description);
    } catch (const std::invalid_argument&) {
        require(true, description);
    } catch (...) {
        require(false, description + " (excepción incorrecta)");
    }
}

bool hasEvenParity(const std::string& frame, const std::size_t parityPosition) {
    unsigned ones = 0;
    for (std::size_t position = 1; position <= frame.size(); ++position) {
        if ((position & parityPosition) != 0 && frame[position - 1] == '1') {
            ++ones;
        }
    }
    return ones % 2 == 0;
}

void testPresentation() {
    require(Presentation::encodeASCII("A") == "01000001", "ASCII de A");
    require(Presentation::encodeASCII("AB") == "0100000101000010", "ASCII de AB");
    expectInvalidArgument([] { Presentation::encodeASCII(""); }, "mensaje vacío");
}

void testHamming() {
    Hamming hamming;
    require(Hamming::requiredParityBits(1) == 2, "r para m=1");
    require(Hamming::requiredParityBits(4) == 3, "r para m=4");
    require(Hamming::requiredParityBits(8) == 4, "r para m=8");
    require(Hamming::requiredParityBits(16) == 5, "r para m=16");

    const std::string frame = hamming.encode("1011");
    require(frame.size() == 7, "longitud Hamming para cuatro bits");
    require(frame == "0110011", "orden y posiciones de Hamming para 1011");
    for (std::size_t parity = 1; parity <= frame.size(); parity *= 2) {
        require(hasEvenParity(frame, parity), "paridad par en posición " + std::to_string(parity));
    }

    const std::string longer = hamming.encode(Presentation::encodeASCII("AB"));
    require(longer.size() == 21, "longitud Hamming para 16 bits");
    require(longer.find_first_not_of("01") == std::string::npos, "salida Hamming binaria");
    expectInvalidArgument([&] { hamming.encode(""); }, "Hamming rechaza vacío");
    expectInvalidArgument([&] { hamming.encode("0102"); }, "Hamming rechaza no binario");
    expectInvalidArgument([] { Hamming::requiredParityBits(0); }, "r rechaza cero bits");
}

void testNoise() {
    const NoiseResult unchanged = Noise::apply("010011", 0.0, 123);
    require(unchanged.frame == "010011" && unchanged.bitsChanged == 0, "ruido p=0");
    const NoiseResult inverted = Noise::apply("010011", 1.0, 123);
    require(inverted.frame == "101100" && inverted.bitsChanged == 6, "ruido p=1");
    require(Noise::apply("010011", 0.5, 42).frame ==
                Noise::apply("010011", 0.5, 42).frame,
            "semilla reproducible");
    expectInvalidArgument([] { Noise::apply("", 0.1); }, "ruido rechaza vacío");
    expectInvalidArgument([] { Noise::apply("012", 0.1); }, "ruido rechaza no binario");
    expectInvalidArgument([] { Noise::apply("01", -0.1); }, "ruido rechaza p negativo");
    expectInvalidArgument([] { Noise::apply("01", 1.1); }, "ruido rechaza p mayor que uno");
}

void testProtocol() {
    require(Protocol::buildPacket('H', "010010101001") == "H|12|010010101001\n",
            "paquete exacto");
    require(Protocol::buildPacket('F', "01") == "F|2|01\n", "tipo F reservado");
    expectInvalidArgument([] { Protocol::buildPacket('X', "01"); }, "tipo inválido");
    expectInvalidArgument([] { Protocol::buildPacket('H', ""); }, "trama vacía");
    expectInvalidArgument([] { Protocol::buildPacket('H', "02"); }, "trama no binaria");
}

}  // namespace

int main() {
    testPresentation();
    testHamming();
    testNoise();
    testProtocol();
    if (failures == 0) {
        std::cout << "Todas las pruebas pasaron.\n";
        return 0;
    }
    std::cerr << failures << " prueba(s) fallaron.\n";
    return 1;
}
