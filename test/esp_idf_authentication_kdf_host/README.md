# ESP-IDF PBKDF2-HMAC-SHA-256 compatibility test (Issue #230)

This ESP-IDF Linux-target test checks that the PBKDF2-HMAC-SHA-256 results of the
ESP-IDF mbedtls/PSA stack stay byte-identical across ESP-IDF bugfix upgrades.
It uses no device flash and no product mutation (test code only).

1. **Public vectors** (RFC 7914 section 11 and the widely published
   PBKDF2-HMAC-SHA-256 vectors with 1, 2 and 4096 iterations) run through the
   same PSA call sequence as the production adapter. The production adapter
   accepts only its fixed parameters (work factor 10000, 16 B salt, 32 B output),
   so public vectors with other iteration counts cannot pass through it.
2. **Production adapter** `EspIdfPbkdf2HmacSha256` with production parameters
   against an independently computed expected value
   (`hashlib.pbkdf2_hmac('sha256', secret, salt, 10000, 32)`, secret bytes
   `0x30..0x3b`, salt bytes `0xa0..0xaf`).

Inputs are byte arrays, not readable password literals. **Limit:** the Linux
target exercises the mbedtls software path; a possible ESP32 hardware
acceleration path is not covered by this test.

Like the other `esp_idf_*_host` tests this is a manual host test and not part of
`scripts/run_pre_ready_gates.sh`. With the ESP-IDF environment active:

```bash
idf.py -C test/esp_idf_authentication_kdf_host \
  -B /tmp/build_issue230_authentication_kdf_host build
/tmp/build_issue230_authentication_kdf_host/issue230_authentication_kdf_host.elf
```
