#include "link/Factory.h"
#include "link/Fletcher.h"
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
    require(Presentation::encodeASCII("Hola") == "01001000011011110110110001100001",
            "ASCII de Hola");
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

    const std::string encodedA = hamming.encode(Presentation::encodeASCII("A"));
    require(encodedA == "100010010001", "Hamming de A");
    require(hamming.paddingBitCount(8) == 0, "Hamming sin padding");
    require(hamming.integrityBitCount(8) == 4, "Hamming integridad de A");
    require(std::string(hamming.algorithmId()) == "H", "id Hamming");

    const std::string longer = hamming.encode(Presentation::encodeASCII("AB"));
    require(longer.size() == 21, "longitud Hamming para 16 bits");
    require(longer.find_first_not_of("01") == std::string::npos, "salida Hamming binaria");
    expectInvalidArgument([&] { hamming.encode(""); }, "Hamming rechaza vacío");
    expectInvalidArgument([&] { hamming.encode("0102"); }, "Hamming rechaza no binario");
    expectInvalidArgument([] { Hamming::requiredParityBits(0); }, "r rechaza cero bits");
}

void testFletcher() {
    const Fletcher f8(8);
    const Fletcher f16(16);
    const Fletcher f32(32);

    require(std::string(f8.algorithmId()) == "F8", "id F8");
    require(std::string(f16.algorithmId()) == "F16", "id F16");
    require(std::string(f32.algorithmId()) == "F32", "id F32");
    expectInvalidArgument([] { Fletcher invalid(24); }, "Fletcher rechaza ancho inválido");

    const std::string a = Presentation::encodeASCII("A");
    const std::string ab = Presentation::encodeASCII("AB");
    const std::string abc = Presentation::encodeASCII("ABC");
    const std::string abcd = Presentation::encodeASCII("ABCD");
    const std::string zero = Presentation::encodeASCII(std::string(1, '\0'));
    const std::string ones = Presentation::encodeASCII("\xFF");

    require(f8.encode(a) == "010000010100000101000001", "F8 de A");
    require(f8.paddingBitCount(8) == 0, "F8 sin padding en un byte");
    require(f8.integrityBitCount(8) == 16, "checksum F8");
    require(f8.encode(a).size() == 24, "trama F8 de un byte");

    require(f8.encode(ab) == "01000001010000101100010010000011", "F8 de AB");
    require(f8.encode(zero) == std::string(24, '0'), "F8 de NUL");
    require(f8.encode(ones) == "111111110000000000000000", "F8 de 0xFF");

    require(f16.paddingBitCount(8) == 8, "F16 padding de un byte");
    require(f16.encode(a) == "010000010000000001000001000000000100000100000000", "F16 de A");
    require(f16.integrityBitCount(8) == 32, "checksum F16");
    require(f16.paddingBitCount(16) == 0, "F16 sin padding en dos bytes");
    require(f16.encode(ab) == "010000010100001001000001010000100100000101000010", "F16 de AB");
    require(f16.encode(abc) ==
                "0100000101000010010000110000000011000101100001001000010001000010",
            "F16 de ABC con padding");

    require(f32.paddingBitCount(8) == 24, "F32 padding de un byte");
    require(f32.integrityBitCount(8) == 64, "checksum F32");
    require(f32.encode(a) ==
                "01000001000000000000000000000000010000010000000000000000000000000100000100000000"
                "0000000000000000",
            "F32 de A");
    require(f32.paddingBitCount(32) == 0, "F32 sin padding en cuatro bytes");
    require(f32.encode(abcd).size() == 96, "trama F32 de cuatro bytes");
    require(f32.encode(abcd) == f32.encode(abcd), "F32 determinista");
    require(f8.encode(ab) == f8.encode(ab), "F8 determinista");

    const std::string f8Frame = f8.encode(a);
    require(f8Frame.substr(0, 8) == a, "F8 conserva datos");
    require(f8Frame.size() - 8 - 16 == 0, "overhead F8 = checksum");
    require(f16.encode(a).substr(0, 8) == a, "F16 conserva datos originales al inicio");
    require(f16.encode(a).substr(8, 8) == "00000000", "F16 padding al final de datos");

    expectInvalidArgument([&] { f8.encode(""); }, "Fletcher rechaza vacío");
    expectInvalidArgument([&] { f8.encode("0102"); }, "Fletcher rechaza no binario");

    require(createLinkAlgorithm("F16")->encode(a) == f16.encode(a), "fábrica F16");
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

    const Fletcher f8(8);
    const std::string fletcherFrame = f8.encode(Presentation::encodeASCII("A"));
    const NoiseResult allFlipped = Noise::apply(fletcherFrame, 1.0, 7);
    require(allFlipped.bitsChanged == fletcherFrame.size(), "ruido altera también el checksum Fletcher");
    require(allFlipped.frame.substr(allFlipped.frame.size() - 16) !=
                fletcherFrame.substr(fletcherFrame.size() - 16),
            "checksum Fletcher invertido con p=1");

    const NoiseResult flipped = Noise::flipAt("010011", 0);
    require(flipped.frame == "110011" && flipped.bitsChanged == 1, "flipAt primer bit");
    expectInvalidArgument([] { Noise::flipAt("01", 2); }, "flipAt fuera de rango");
}

void testProtocol() {
    require(Protocol::buildPacket("H", 8, "100010010001") == "H|8|12|100010010001\n",
            "paquete Hamming exacto");
    require(Protocol::buildPacket("F8", 8, "010000010100000101000001") ==
                "F8|8|24|010000010100000101000001\n",
            "paquete F8 exacto");
    require(Protocol::buildPacket("F16", 8, std::string(48, '0')) ==
                "F16|8|48|" + std::string(48, '0') + "\n",
            "paquete F16 con DATA_BITS y FRAME_BITS");
    require(Protocol::buildPacket("F32", 8, std::string(96, '0')) ==
                "F32|8|96|" + std::string(96, '0') + "\n",
            "paquete F32 con DATA_BITS y FRAME_BITS");

    expectInvalidArgument([] { Protocol::buildPacket("X", 8, "100010010001"); }, "tipo inválido");
    expectInvalidArgument([] { Protocol::buildPacket("F", 8, std::string(24, '0')); },
                          "tipo F genérico inválido");
    expectInvalidArgument([] { Protocol::buildPacket("H", 8, ""); }, "trama vacía");
    expectInvalidArgument([] { Protocol::buildPacket("H", 8, "100010010002"); }, "trama no binaria");
    expectInvalidArgument([] { Protocol::buildPacket("H", 0, "100010010001"); }, "DATA_BITS cero");
    expectInvalidArgument([] { Protocol::buildPacket("H", 7, "0110011"); }, "DATA_BITS no múltiplo de 8");
    expectInvalidArgument([] { Protocol::buildPacket("H", 8, "01"); }, "FRAME_BITS incompatible");
    expectInvalidArgument([] { Protocol::buildPacket("F8", 8, std::string(16, '0')); },
                          "F8 con tamaño incorrecto");
}

}  // namespace

int main() {
    testPresentation();
    testHamming();
    testFletcher();
    testNoise();
    testProtocol();
    if (failures == 0) {
        std::cout << "Todas las pruebas pasaron.\n";
        return 0;
    }
    std::cerr << failures << " prueba(s) fallaron.\n";
    return 1;
}
