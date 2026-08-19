#include "application/Application.h"

#include "link/Factory.h"
#include "noise/Noise.h"
#include "presentation/Presentation.h"
#include "protocol/Protocol.h"
#include "transmission/TcpClient.h"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

struct SenderConfig {
    std::string message;
    std::string algorithm;
    double probability = 0.0;
    std::string host;
    std::uint16_t port = 0;
    std::optional<std::uint64_t> seed;
    std::optional<std::size_t> flipBit;
    bool metricsJson = false;
    std::uint32_t repeat = 1;
};

void printUsage() {
    std::cerr
        << "Uso interactivo:\n"
        << "  emisor\n\n"
        << "Uso no interactivo:\n"
        << "  emisor --message TEXTO --algorithm H|F8|F16|F32 \\\n"
        << "         --error-probability P --host IPv4 --port N \\\n"
        << "         [--seed N] [--flip-bit N] [--repeat N] [--metrics-json]\n";
}

std::string readNonEmpty(const std::string& prompt) {
    for (;;) {
        std::cout << prompt;
        std::string value;
        if (!std::getline(std::cin, value)) {
            throw std::runtime_error("La entrada estándar terminó inesperadamente");
        }
        if (!value.empty()) {
            return value;
        }
        std::cerr << "El valor no puede estar vacío.\n";
    }
}

double parseProbability(const std::string& text) {
    std::size_t used = 0;
    const double value = std::stod(text, &used);
    if (used == text.size() && value >= 0.0 && value <= 1.0) {
        return value;
    }
    throw std::invalid_argument("probabilidad");
}

std::uint16_t parsePort(const std::string& text) {
    std::size_t used = 0;
    const unsigned long value = std::stoul(text, &used);
    if (used == text.size() && value > 0 &&
        value <= std::numeric_limits<std::uint16_t>::max()) {
        return static_cast<std::uint16_t>(value);
    }
    throw std::invalid_argument("puerto");
}

std::uint64_t parseUnsigned(const std::string& text) {
    std::size_t used = 0;
    const unsigned long long value = std::stoull(text, &used);
    if (used != text.size()) {
        throw std::invalid_argument("entero");
    }
    return static_cast<std::uint64_t>(value);
}

double readProbability() {
    for (;;) {
        const std::string text = readNonEmpty("Probabilidad de error [0.0 - 1.0]: ");
        try {
            return parseProbability(text);
        } catch (const std::exception&) {
            std::cerr << "Ingrese un número entre 0.0 y 1.0.\n";
        }
    }
}

std::uint16_t readPort() {
    for (;;) {
        const std::string text = readNonEmpty("Puerto: ");
        try {
            return parsePort(text);
        } catch (const std::exception&) {
            std::cerr << "Ingrese un puerto entre 1 y 65535.\n";
        }
    }
}

std::string readAlgorithm() {
    for (;;) {
        std::cout << "\nAlgoritmo:\n1. Hamming\n2. Fletcher\n";
        const std::string option = readNonEmpty("Seleccione: ");
        if (option == "1") {
            return "H";
        }
        if (option == "2") {
            for (;;) {
                std::cout << "\nTamaño de bloque:\n1. 8 bits\n2. 16 bits\n3. 32 bits\n";
                const std::string width = readNonEmpty("Seleccione: ");
                if (width == "1") {
                    return "F8";
                }
                if (width == "2") {
                    return "F16";
                }
                if (width == "3") {
                    return "F32";
                }
                std::cerr << "Seleccione una opción válida.\n";
            }
        }
        std::cerr << "Seleccione una opción válida.\n";
    }
}

SenderConfig readInteractiveConfig() {
    SenderConfig config;
    std::cout << "=== EMISOR ===\n\n";
    config.message = readNonEmpty("Mensaje: ");
    config.algorithm = readAlgorithm();
    config.probability = readProbability();
    config.host = readNonEmpty("IP receptor (IPv4): ");
    config.port = readPort();
    return config;
}

const char* requireValue(const int argc, char** argv, int& index, const char* flag) {
    if (index + 1 >= argc) {
        throw std::invalid_argument(std::string("Falta el valor de ") + flag);
    }
    return argv[++index];
}

SenderConfig parseArgs(const int argc, char** argv) {
    SenderConfig config;
    bool hasProbability = false;
    for (int index = 1; index < argc; ++index) {
        const std::string flag = argv[index];
        if (flag == "--help" || flag == "-h") {
            printUsage();
            throw std::runtime_error("help");
        }
        if (flag == "--message") {
            config.message = requireValue(argc, argv, index, "--message");
        } else if (flag == "--algorithm") {
            config.algorithm = requireValue(argc, argv, index, "--algorithm");
            if (!isKnownAlgorithmId(config.algorithm)) {
                throw std::invalid_argument("Algoritmo no reconocido");
            }
        } else if (flag == "--error-probability") {
            config.probability = parseProbability(requireValue(argc, argv, index, "--error-probability"));
            hasProbability = true;
        } else if (flag == "--host") {
            config.host = requireValue(argc, argv, index, "--host");
        } else if (flag == "--port") {
            config.port = parsePort(requireValue(argc, argv, index, "--port"));
        } else if (flag == "--seed") {
            config.seed = parseUnsigned(requireValue(argc, argv, index, "--seed"));
        } else if (flag == "--flip-bit") {
            config.flipBit = static_cast<std::size_t>(
                parseUnsigned(requireValue(argc, argv, index, "--flip-bit")));
        } else if (flag == "--repeat") {
            const std::uint64_t repeat = parseUnsigned(requireValue(argc, argv, index, "--repeat"));
            if (repeat == 0 || repeat > std::numeric_limits<std::uint32_t>::max()) {
                throw std::invalid_argument("repeat debe ser mayor que cero");
            }
            config.repeat = static_cast<std::uint32_t>(repeat);
        } else if (flag == "--metrics-json") {
            config.metricsJson = true;
        } else {
            throw std::invalid_argument("Argumento no reconocido: " + flag);
        }
    }

    if (config.message.empty() || config.algorithm.empty() || config.host.empty() ||
        config.port == 0 || (!hasProbability && !config.flipBit.has_value())) {
        throw std::invalid_argument("Faltan argumentos obligatorios");
    }
    return config;
}

std::string jsonNumber(const double value) {
    std::ostringstream out;
    out << std::setprecision(17) << value;
    return out.str();
}

std::string metricsJsonLine(const SenderConfig& config,
                            const LinkAlgorithm& algorithm,
                            const std::size_t dataBits,
                            const NoiseResult& noisy,
                            const std::optional<std::uint64_t>& seedUsed) {
    const std::size_t paddingBits = algorithm.paddingBitCount(dataBits);
    const std::size_t integrityBits = algorithm.integrityBitCount(dataBits);
    const std::size_t transmittedBits = noisy.frame.size();
    const std::size_t overheadBits = transmittedBits - dataBits;
    const double overheadRatio =
        dataBits == 0 ? 0.0 : static_cast<double>(overheadBits) / static_cast<double>(dataBits);

    std::ostringstream out;
    out << "{\"algorithm\":\"" << algorithm.algorithmId() << "\""
        << ",\"dataBits\":" << dataBits
        << ",\"paddingBits\":" << paddingBits
        << ",\"integrityBits\":" << integrityBits
        << ",\"transmittedBits\":" << transmittedBits
        << ",\"overheadBits\":" << overheadBits
        << ",\"overheadRatio\":" << jsonNumber(overheadRatio)
        << ",\"errorProbability\":" << jsonNumber(config.flipBit ? 0.0 : config.probability)
        << ",\"bitsChanged\":" << noisy.bitsChanged
        << ",\"seed\":";
    if (seedUsed) {
        out << *seedUsed;
    } else {
        out << "null";
    }
    out << "}";
    return out.str();
}

void printHumanReport(const SenderConfig& config,
                      const std::string& dataBits,
                      const LinkAlgorithm& algorithm,
                      const std::string& encodedFrame,
                      const NoiseResult& noisy,
                      const std::string& packet) {
    const std::size_t paddingBits = algorithm.paddingBitCount(dataBits.size());
    const std::size_t integrityBits = algorithm.integrityBitCount(dataBits.size());
    const std::size_t transmittedBits = noisy.frame.size();
    const std::size_t overheadBits = transmittedBits - dataBits.size();
    const double overheadRatio =
        static_cast<double>(overheadBits) / static_cast<double>(dataBits.size());

    std::ostream& out = config.metricsJson ? std::cerr : std::cout;
    out << "\nMensaje original:\n" << config.message
        << "\n\nASCII binario:\n" << dataBits
        << "\n\nAlgoritmo:\n" << algorithm.name()
        << "\n\nTrama antes del ruido:\n" << encodedFrame
        << "\n\nTrama después del ruido:\n" << noisy.frame
        << "\n\nBits de datos: " << dataBits.size()
        << "\nBits de padding: " << paddingBits
        << "\nBits de integridad: " << integrityBits
        << "\nBits transmitidos: " << transmittedBits
        << "\nBits de overhead: " << overheadBits
        << "\nOverhead relativo: " << overheadRatio
        << "\nBits modificados: " << noisy.bitsChanged
        << "\n\nPaquete a transmitir:\n" << packet;
}

int transmit(const SenderConfig& config) {
    const auto algorithm = createLinkAlgorithm(config.algorithm);
    const std::string dataBits = Presentation::encodeASCII(config.message);
    const std::string encodedFrame = algorithm->encode(dataBits);

    for (std::uint32_t trial = 0; trial < config.repeat; ++trial) {
        std::optional<std::uint64_t> seedUsed = config.seed;
        if (config.seed && config.repeat > 1) {
            seedUsed = *config.seed + trial;
        }

        NoiseResult noisy;
        if (config.flipBit) {
            noisy = Noise::flipAt(encodedFrame, *config.flipBit);
        } else {
            noisy = Noise::apply(encodedFrame, config.probability, seedUsed);
        }

        const std::string packet =
            Protocol::buildPacket(algorithm->algorithmId(), dataBits.size(), noisy.frame);

        if (!config.metricsJson || trial == 0) {
            printHumanReport(config, dataBits, *algorithm, encodedFrame, noisy, packet);
        }

        TcpClient::send(config.host, config.port, packet);
        if (config.metricsJson) {
            std::cout << metricsJsonLine(config, *algorithm, dataBits.size(), noisy, seedUsed)
                      << '\n';
        } else {
            std::cout << "Paquete transmitido correctamente.\n";
        }
    }
    return 0;
}

}  // namespace

int Application::run(const int argc, char** argv) const {
    try {
        if (argc <= 1) {
            return transmit(readInteractiveConfig());
        }
        try {
            return transmit(parseArgs(argc, argv));
        } catch (const std::runtime_error& error) {
            if (std::string(error.what()) == "help") {
                return 0;
            }
            throw;
        }
    } catch (const std::invalid_argument& error) {
        std::cerr << "Error: " << error.what() << '\n';
        printUsage();
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
