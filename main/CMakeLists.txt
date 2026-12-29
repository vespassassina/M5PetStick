idf_component_register(SRCS "main.cpp" "../core/game.cpp" "../core/render.cpp"
                       INCLUDE_DIRS "../core"
                       REQUIRES esp_lcd esp_driver_gpio esp_driver_spi esp_driver_i2c esp_driver_ledc nvs_flash esp_timer)
