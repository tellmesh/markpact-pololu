cmake_minimum_required(VERSION 3.16)

# protocol_examples_common provides the example_connect() helper used for board-specific
# Wi-Fi/Ethernet setup. It is part of ESP-IDF examples/common_components.
set(EXTRA_COMPONENT_DIRS "$ENV{IDF_PATH}/examples/common_components/protocol_examples_common")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(uritic_esp32p4_usb)
