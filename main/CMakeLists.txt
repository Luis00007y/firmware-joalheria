idf_component_register(
    SRCS "main.c" "entradas.c" "saidas.c" "motor.c" "energia.c" "nfc.c" "cartoes.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_gpio esp_driver_uart esp_adc esp_timer
)
