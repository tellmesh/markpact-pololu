#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

typedef struct {
    bool connected;
    bool energized;
    bool position_uncertain;
    int32_t current_position;
    int32_t target_position;
    int32_t current_velocity;
    uint16_t error_status;
    uint8_t operation_state;
    uint16_t vin_mv;
} tic_usb_status_t;

esp_err_t tic_usb_start(void);
esp_err_t tic_usb_get_status(tic_usb_status_t *out);
esp_err_t tic_usb_energize(void);
esp_err_t tic_usb_exit_safe_start(void);
esp_err_t tic_usb_deenergize(void);
esp_err_t tic_usb_halt_and_hold(void);
esp_err_t tic_usb_go_home(bool forward);
esp_err_t tic_usb_set_target_position(int32_t pos);
esp_err_t tic_usb_set_max_speed(uint32_t speed_units);
esp_err_t tic_usb_set_max_accel(uint32_t accel_units);
