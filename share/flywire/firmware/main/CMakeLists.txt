idf_component_register(SRCS "app_main.cpp"
                       INCLUDE_DIRS ".."
                       PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_timer)
