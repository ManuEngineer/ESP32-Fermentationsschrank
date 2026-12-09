// Issue #230: PBKDF2-HMAC-SHA-256 Kompatibilitaetsnachweis gegen die
// tatsaechliche ESP-IDF-mbedtls/PSA (Linux-Target, Softwarepfad).
//
// Teil 1: oeffentliche Vektoren ueber denselben PSA-Aufrufpfad wie der
// produktive Adapter (RFC 7914 Abschnitt 11 und die verbreiteten
// PBKDF2-HMAC-SHA-256-Vektoren mit 1, 2 und 4096 Iterationen).
// Teil 2: der produktive Adapter `EspIdfPbkdf2HmacSha256` mit den
// Produktionsparametern gegen einen unabhaengig berechneten Erwartungswert
// (Python `hashlib.pbkdf2_hmac`, siehe README). Eingaben sind Bytefelder, keine
// lesbaren Passwortliterale. Nur Testcode, keine Produktaenderung.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "esp_idf_authentication_kdf.hpp"
#include "psa/crypto.h"

namespace {

using Bytes = std::vector<std::uint8_t>;

std::string toHex(const Bytes& bytes) {
    constexpr char hex[] = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2U);
    for (const std::uint8_t value : bytes) {
        out.push_back(hex[value >> 4U]);
        out.push_back(hex[value & 0x0FU]);
    }
    return out;
}

// Derselbe PSA-Aufrufpfad wie in main/esp_idf_authentication_kdf.cpp, aber
// mit frei waehlbaren Parametern fuer die oeffentlichen Vektoren.
bool psaPbkdf2(const Bytes& password, const Bytes& salt, std::uint32_t cost,
               Bytes& out) {
    if (psa_crypto_init() != PSA_SUCCESS) return false;
    psa_key_derivation_operation_t operation =
        PSA_KEY_DERIVATION_OPERATION_INIT;
    psa_status_t status = psa_key_derivation_setup(
        &operation, PSA_ALG_PBKDF2_HMAC(PSA_ALG_SHA_256));
    if (status == PSA_SUCCESS) {
        status = psa_key_derivation_input_integer(
            &operation, PSA_KEY_DERIVATION_INPUT_COST, cost);
    }
    if (status == PSA_SUCCESS) {
        status = psa_key_derivation_input_bytes(&operation,
                                                PSA_KEY_DERIVATION_INPUT_SALT,
                                                salt.data(), salt.size());
    }
    if (status == PSA_SUCCESS) {
        status = psa_key_derivation_input_bytes(
            &operation, PSA_KEY_DERIVATION_INPUT_PASSWORD, password.data(),
            password.size());
    }
    if (status == PSA_SUCCESS) {
        status =
            psa_key_derivation_output_bytes(&operation, out.data(), out.size());
    }
    const psa_status_t abortStatus = psa_key_derivation_abort(&operation);
    return status == PSA_SUCCESS && abortStatus == PSA_SUCCESS;
}

struct PublicVector {
    const char* name;
    Bytes password;
    Bytes salt;
    std::uint32_t cost;
    std::size_t outputBytes;
    std::string_view expectedHex;
};

// Eingaben als Bytefelder (ASCII-Werte der veroeffentlichten Vektoren).
const Bytes kPasswordA{0x70, 0x61, 0x73, 0x73, 0x77, 0x6f, 0x72, 0x64};
const Bytes kSaltA{0x73, 0x61, 0x6c, 0x74};
const Bytes kPasswordRfc7914{0x70, 0x61, 0x73, 0x73, 0x77, 0x64};

bool runPublicVectors() {
    const std::vector<PublicVector> vectors{
        {"RFC7914_S11_c1_64B", kPasswordRfc7914, kSaltA, 1U, 64U,
         "55ac046e56e3089fec1691c22544b605f94185216dde0465e68b9d57c20dacbc"
         "49ca9cccf179b645991664b39d77ef317c71b845b1e30bd509112041d3a19783"},
        {"PUBLIC_c1_32B", kPasswordA, kSaltA, 1U, 32U,
         "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b"},
        {"PUBLIC_c2_32B", kPasswordA, kSaltA, 2U, 32U,
         "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43"},
        {"PUBLIC_c4096_32B", kPasswordA, kSaltA, 4096U, 32U,
         "c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a"},
    };
    bool ok = true;
    for (const PublicVector& vector : vectors) {
        Bytes actual(vector.outputBytes, 0U);
        const bool derived =
            psaPbkdf2(vector.password, vector.salt, vector.cost, actual);
        const bool match = derived && toHex(actual) == vector.expectedHex;
        std::cout << "PBKDF2_PUBLIC_VECTOR " << vector.name << "="
                  << (match ? "PASS" : "FAIL") << "\n";
        ok = ok && match;
    }
    return ok;
}

bool runProductionAdapter() {
    // Testmuster als Bytefelder: Geheimnis 0x30..0x3b, Salt 0xa0..0xaf.
    std::string secret;
    for (std::uint8_t value = 0x30U; value < 0x3cU; ++value) {
        secret.push_back(static_cast<char>(value));
    }
    fermentation::AuthVerifier parameters;  // Produktionsparameter (Defaults)
    for (std::size_t index = 0U; index < parameters.salt.size(); ++index) {
        parameters.salt[index] = static_cast<std::uint8_t>(0xA0U + index);
    }
    // Unabhaengig berechnet: hashlib.pbkdf2_hmac('sha256', secret, salt,
    // 10000, 32).
    constexpr std::string_view expected{
        "99a5fa88e7c8e7d09339c24a312caee10a45a55bbc743895ba709525a3fc89c5"};

    device_platform_esp_idf::EspIdfPbkdf2HmacSha256 kdf;
    std::array<std::uint8_t, fermentation::kAuthenticationVerifierBytes> out{};
    const bool derived = kdf.derive(secret, parameters, out);
    const bool match =
        derived && toHex(Bytes(out.begin(), out.end())) == expected;
    std::cout << "PBKDF2_PRODUCTION_ADAPTER_KNOWN_ANSWER="
              << (match ? "PASS" : "FAIL") << "\n";
    return match;
}

}  // namespace

// Wird von app_main (host_stubs.cpp) aufgerufen. Rueckgabe 0 = PASS.
int runCompatibilityTest() {
    const bool publicOk = runPublicVectors();
    const bool adapterOk = runProductionAdapter();
    if (!publicOk || !adapterOk) {
        std::cerr << "PBKDF2_COMPATIBILITY=FAIL\n";
        return 1;
    }
    std::cout << "PBKDF2_COMPATIBILITY=PASS\n";
    return 0;
}
