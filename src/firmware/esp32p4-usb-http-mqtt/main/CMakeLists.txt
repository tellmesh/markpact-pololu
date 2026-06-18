idf_component_register(
  SRCS "main.c" "tic_usb.c"
  INCLUDE_DIRS "."
  REQUIRES esp_http_server mqtt json nvs_flash esp_netif esp_event protocol_examples_common usb
)
