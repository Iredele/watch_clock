# Recursive: subsystem/ holds one *_config.c per odi_stack subsystem this
# product wires up; app-level files (not subsystem wiring) stay at this
# root instead.
file(GLOB_RECURSE SOURCES "*.c")

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS "../include" "."
    REQUIRES    board odi_connectivity odi_web_server
                esp_http_client esp_timer nvs_flash
    EMBED_FILES "index.html" "about.html" "analog.html"
)
