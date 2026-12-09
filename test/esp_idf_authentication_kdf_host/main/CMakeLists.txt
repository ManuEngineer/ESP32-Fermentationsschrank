set(PRODUCT_MAIN_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../main")
set(APP_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../lib/fermentation_app/src")

idf_component_register(
    SRCS
        "test_main.cpp"
        "host_stubs.cpp"
        "${PRODUCT_MAIN_DIR}/esp_idf_authentication_kdf.cpp"
    INCLUDE_DIRS
        "${PRODUCT_MAIN_DIR}"
        "${APP_SOURCE_DIR}"
    REQUIRES
        device_platform
        mbedtls
)

target_compile_options(${COMPONENT_LIB} PRIVATE "-std=gnu++17")
