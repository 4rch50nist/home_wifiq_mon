idf_component_register(SRCS 
"app_main.cpp"
"wifi_man.cpp"
"discovery.cpp"
"auth.cpp"
"monocypher.c" 
"monocypher-ed25519.c"
                   INCLUDE_DIRS "."
REQUIRES esp_wifi nvs_flash mdns)
