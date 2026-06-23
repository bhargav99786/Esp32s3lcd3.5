idf_component_register(SRCS "main.cpp" "web_server.cpp"
                    INCLUDE_DIRS "." REQUIRES esp_https_server PRIV_REQUIRES nvs_flash lvgl_ui esp_port)
