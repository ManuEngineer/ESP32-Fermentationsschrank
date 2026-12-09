// Linux-Target-Stubs (wie test/esp_idf_replay_digest_host), bewusst ohne
// mbedtls-/PSA-Header, damit die C-Deklarationen nicht kollidieren.
#include <cstddef>
#include <cstdlib>
#include <iostream>

int runCompatibilityTest();

extern "C" void* esp_mbedtls_mem_calloc(std::size_t count, std::size_t size) {
    return std::calloc(count, size);
}

extern "C" void esp_mbedtls_mem_free(void* pointer) { std::free(pointer); }

// Auf dem Linux-Target startet ESP-IDF den Scheduler und ruft app_main in einer
// Task; das Ergebnis wird ueber den Prozess-Exitcode gemeldet.
extern "C" void app_main() {
    const int result = runCompatibilityTest();
    std::cout.flush();
    std::exit(result);
}
