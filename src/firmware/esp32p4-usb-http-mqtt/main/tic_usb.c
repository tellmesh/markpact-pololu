#include "tic_usb.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "usb/usb_host.h"
#include "usb/usb_types_ch9.h"

#define TIC_VENDOR_ID        CONFIG_URITIC_TIC_VENDOR_ID
#define TIC_PRODUCT_ID_MATCH CONFIG_URITIC_TIC_PRODUCT_ID

#define TIC_CMD_SET_TARGET_POSITION 0xE0
#define TIC_CMD_HALT_AND_HOLD       0x89
#define TIC_CMD_GO_HOME             0x97
#define TIC_CMD_DEENERGIZE          0x86
#define TIC_CMD_ENERGIZE            0x85
#define TIC_CMD_EXIT_SAFE_START     0x83
#define TIC_CMD_SET_MAX_SPEED       0xE6
#define TIC_CMD_SET_MAX_ACCEL       0xEA
#define TIC_CMD_GET_VARIABLE        0xA1

#define TIC_VAR_OPERATION_STATE     0x00
#define TIC_VAR_MISC_FLAGS1         0x01
#define TIC_VAR_ERROR_STATUS        0x02
#define TIC_VAR_TARGET_POSITION     0x0A
#define TIC_VAR_CURRENT_POSITION    0x22
#define TIC_VAR_CURRENT_VELOCITY    0x26
#define TIC_VAR_VIN_VOLTAGE         0x33

static const char *TAG = "tic_usb";

static usb_host_client_handle_t s_client;
static usb_device_handle_t s_dev;
static uint8_t s_dev_addr;
static bool s_connected;
static SemaphoreHandle_t s_dev_mutex;

typedef struct {
    usb_transfer_t *transfer;
    SemaphoreHandle_t done;
    esp_err_t result;
} sync_xfer_t;

static int32_t le32(const uint8_t *p) { return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24)); }
static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }

static void daemon_task(void *arg) {
    while (1) {
        uint32_t flags = 0;
        usb_host_lib_handle_events(portMAX_DELAY, &flags);
    }
}

static void client_event_cb(const usb_host_client_event_msg_t *event_msg, void *arg) {
    switch (event_msg->event) {
    case USB_HOST_CLIENT_EVENT_NEW_DEV:
        s_dev_addr = event_msg->new_dev.address;
        break;
    case USB_HOST_CLIENT_EVENT_DEV_GONE:
        if (s_dev) {
            usb_host_device_close(s_client, s_dev);
            s_dev = NULL;
        }
        s_connected = false;
        ESP_LOGW(TAG, "Tic USB disconnected");
        break;
    default:
        break;
    }
}

static void try_open_device(void) {
    if (!s_dev_addr || s_dev) return;
    usb_device_handle_t dev = NULL;
    if (usb_host_device_open(s_client, s_dev_addr, &dev) != ESP_OK) return;
    const usb_device_desc_t *desc = NULL;
    if (usb_host_get_device_descriptor(dev, &desc) == ESP_OK && desc && desc->idVendor == TIC_VENDOR_ID && (TIC_PRODUCT_ID_MATCH == 0 || desc->idProduct == TIC_PRODUCT_ID_MATCH)) {
        s_dev = dev;
        s_connected = true;
        ESP_LOGI(TAG, "Pololu Tic opened on USB address %u (vid=0x%04x pid=0x%04x)", s_dev_addr, desc->idVendor, desc->idProduct);
        return;
    }
    usb_host_device_close(s_client, dev);
}

static void client_task(void *arg) {
    usb_host_client_config_t cfg = {
        .is_synchronous = false,
        .max_num_event_msg = 8,
        .async = {.client_event_callback = client_event_cb, .callback_arg = NULL},
    };
    ESP_ERROR_CHECK(usb_host_client_register(&cfg, &s_client));
    while (1) {
        usb_host_client_handle_events(s_client, pdMS_TO_TICKS(50));
        try_open_device();
    }
}

esp_err_t tic_usb_start(void) {
    s_dev_mutex = xSemaphoreCreateMutex();
    usb_host_config_t host_cfg = {
        .skip_phy_setup = false,
        .intr_flags = ESP_INTR_FLAG_LEVEL1,
    };
    ESP_ERROR_CHECK(usb_host_install(&host_cfg));
    xTaskCreatePinnedToCore(daemon_task, "usb_daemon", 4096, NULL, 20, NULL, 0);
    xTaskCreatePinnedToCore(client_task, "tic_usb_client", 6144, NULL, 10, NULL, 0);
    return ESP_OK;
}

static void ctrl_cb(usb_transfer_t *transfer) {
    sync_xfer_t *sx = (sync_xfer_t *)transfer->context;
    sx->result = transfer->status == USB_TRANSFER_STATUS_COMPLETED ? ESP_OK : ESP_FAIL;
    xSemaphoreGive(sx->done);
}

static esp_err_t control(uint8_t bmRequestType, uint8_t bRequest, uint16_t wValue, uint16_t wIndex, uint16_t wLength, uint8_t *data) {
#if CONFIG_URITIC_MOCK_USB
    (void)bmRequestType; (void)bRequest; (void)wValue; (void)wIndex; (void)wLength; (void)data;
    return ESP_OK;
#else
    if (!s_connected || !s_dev) return ESP_ERR_NOT_FOUND;
    xSemaphoreTake(s_dev_mutex, portMAX_DELAY);
    sync_xfer_t sx = {.done = xSemaphoreCreateBinary(), .result = ESP_FAIL};
    usb_transfer_t *t = NULL;
    esp_err_t err = usb_host_transfer_alloc(sizeof(usb_setup_packet_t) + wLength, 0, &t);
    if (err != ESP_OK) { xSemaphoreGive(s_dev_mutex); return err; }
    usb_setup_packet_t *setup = (usb_setup_packet_t *)t->data_buffer;
    setup->bmRequestType = bmRequestType;
    setup->bRequest = bRequest;
    setup->wValue = wValue;
    setup->wIndex = wIndex;
    setup->wLength = wLength;
    if ((bmRequestType & 0x80) == 0 && wLength && data) memcpy(t->data_buffer + sizeof(usb_setup_packet_t), data, wLength);
    t->num_bytes = sizeof(usb_setup_packet_t) + wLength;
    t->device_handle = s_dev;
    t->bEndpointAddress = 0;
    t->callback = ctrl_cb;
    t->context = &sx;
    err = usb_host_transfer_submit_control(s_client, t);
    if (err == ESP_OK && xSemaphoreTake(sx.done, pdMS_TO_TICKS(1000)) == pdTRUE) err = sx.result;
    else if (err == ESP_OK) err = ESP_ERR_TIMEOUT;
    if (err == ESP_OK && (bmRequestType & 0x80) && wLength && data) memcpy(data, t->data_buffer + sizeof(usb_setup_packet_t), wLength);
    usb_host_transfer_free(t);
    vSemaphoreDelete(sx.done);
    xSemaphoreGive(s_dev_mutex);
    return err;
#endif
}

static esp_err_t quick(uint8_t cmd) { return control(0x40, cmd, 0, 0, 0, NULL); }
static esp_err_t write7(uint8_t cmd, uint8_t value) { return control(0x40, cmd, value & 0x7F, 0, 0, NULL); }
static esp_err_t write32(uint8_t cmd, uint32_t value) { return control(0x40, cmd, value & 0xFFFF, value >> 16, 0, NULL); }
static esp_err_t read_block(uint8_t cmd, uint8_t offset, uint8_t len, uint8_t *buf) { return control(0xC0, cmd, 0, offset, len, buf); }

esp_err_t tic_usb_energize(void) { return quick(TIC_CMD_ENERGIZE); }
esp_err_t tic_usb_exit_safe_start(void) { return quick(TIC_CMD_EXIT_SAFE_START); }
esp_err_t tic_usb_deenergize(void) { return quick(TIC_CMD_DEENERGIZE); }
esp_err_t tic_usb_halt_and_hold(void) { return quick(TIC_CMD_HALT_AND_HOLD); }
esp_err_t tic_usb_go_home(bool forward) { return write7(TIC_CMD_GO_HOME, forward ? 1 : 0); }
esp_err_t tic_usb_set_target_position(int32_t pos) { return write32(TIC_CMD_SET_TARGET_POSITION, (uint32_t)pos); }
esp_err_t tic_usb_set_max_speed(uint32_t speed_units) { return write32(TIC_CMD_SET_MAX_SPEED, speed_units); }
esp_err_t tic_usb_set_max_accel(uint32_t accel_units) { return write32(TIC_CMD_SET_MAX_ACCEL, accel_units); }

esp_err_t tic_usb_get_status(tic_usb_status_t *out) {
    if (!out) return ESP_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));
    out->connected = s_connected;
#if CONFIG_URITIC_MOCK_USB
    out->connected = true;
    out->energized = true;
    out->operation_state = 10;
    return ESP_OK;
#endif
    if (!s_connected) return ESP_ERR_NOT_FOUND;
    uint8_t buf[0x39] = {0};
    esp_err_t err = read_block(TIC_CMD_GET_VARIABLE, TIC_VAR_OPERATION_STATE, sizeof(buf), buf);
    if (err != ESP_OK) return err;
    out->operation_state = buf[0x00];
    out->energized = buf[0x01] & 0x01;
    out->position_uncertain = buf[0x01] & 0x02;
    out->error_status = le16(&buf[0x02]);
    out->target_position = le32(&buf[0x0A]);
    out->current_position = le32(&buf[0x22]);
    out->current_velocity = le32(&buf[0x26]);
    out->vin_mv = le16(&buf[0x33]);
    return ESP_OK;
}
