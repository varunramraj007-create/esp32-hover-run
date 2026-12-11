# ESP32 platform layer: screen, sensors, buzzer, NVS and the game loop.
idf_component_register(SRCS "main.c" "display.c" "buzzer.c" "storage.c"
                            "sonar.c" "light.c" "motion.c"
                       INCLUDE_DIRS "."
                       REQUIRES hover_core
                       PRIV_REQUIRES esp_lcd esp_driver_gpio esp_driver_ledc
                                     esp_driver_spi esp_adc esp_timer nvs_flash)
