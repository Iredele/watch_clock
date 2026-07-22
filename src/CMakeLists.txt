file(GLOB SOURCES "*.c")

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS "../include"
    REQUIRES    esp_wifi esp_netif esp_event esp_http_client
                esp_timer nvs_flash lwip esp_http_server
    EMBED_FILES "index.html" "about.html" "analog.html"
)
