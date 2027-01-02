# The StickC Plus2 drives its own hardware; the ESP32-S3 boards go through M5Unified.
if(IDF_TARGET STREQUAL "esp32s3")
  set(board "board_m5.cpp")
else()
  set(board "board.cpp")
endif()
idf_component_register(SRCS "main.cpp" ${board} "net.cpp" "desk.cpp" "claude.cpp" "roll.cpp" "radio.cpp" "../core/game.cpp" "../core/life.cpp" "../core/feast.cpp" "../core/decor.cpp" "../core/render.cpp" "../core/pet.cpp" "../core/scenes.cpp" "../core/world.cpp" "../core/play.cpp" "../core/family.cpp" "../core/moments.cpp" "../core/emote.cpp" "../core/hub.cpp" "../core/photo.cpp" "../core/clock.cpp"
                            "../core/save.cpp" "../core/sense.cpp" "../core/web.cpp" "../core/outside.cpp" "../core/hud.cpp" "../core/self.cpp" "../core/tree.cpp" "../core/journey.cpp" "../core/shop.cpp" "../core/street.cpp" "../core/arcade.cpp" "../core/ride.cpp" "../core/place.cpp" "../core/cave.cpp" "../core/activity.cpp" "../core/outings.cpp" "../core/qr.cpp" "../core/voice.cpp" "../core/song.cpp" "../core/brain.cpp" "../core/claude.cpp" "../core/gif.cpp" "../core/pack.cpp" "../core/beam.cpp" "../core/radar.cpp" "../core/addons.cpp" "../core/cardputer.cpp" "../core/voice_stream.cpp"
                       INCLUDE_DIRS "../core"
                       EMBED_TXTFILES "page.html" "../design/tokens.css" "../design/base.css"
                       REQUIRES esp_lcd esp_driver_gpio esp_driver_spi esp_driver_i2c esp_driver_i2s esp_driver_ledc esp_driver_uart esp_driver_usb_serial_jtag nvs_flash
                                esp_timer esp_partition esp_adc esp_hw_support esp_wifi esp_netif esp_event esp_http_server esp_http_client
                                esp-tls tcp_transport mbedtls lwip bt esp_app_format)
