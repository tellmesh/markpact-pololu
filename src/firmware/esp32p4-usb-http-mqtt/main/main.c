#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_server.h"
#include "mqtt_client.h"
#include "protocol_examples_common.h"
#include "cJSON.h"
#include "tic_usb.h"

static const char *TAG = "uritic_p4";
static esp_mqtt_client_handle_t s_mqtt;

static int64_t clamp64(int64_t v, int64_t lo, int64_t hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int get_int(cJSON *obj, const char *key, int def) { cJSON *v = cJSON_GetObjectItem(obj, key); return cJSON_IsNumber(v) ? v->valueint : def; }
static bool get_bool(cJSON *obj, const char *key, bool def) { cJSON *v = cJSON_GetObjectItem(obj, key); return cJSON_IsBool(v) ? cJSON_IsTrue(v) : def; }
static const char *get_str(cJSON *obj, const char *key, const char *def) { cJSON *v = cJSON_GetObjectItem(obj, key); return cJSON_IsString(v) ? v->valuestring : def; }

static char *json_print(cJSON *root) { char *s = cJSON_PrintUnformatted(root); cJSON_Delete(root); return s; }

static char *make_error(const char *operation, const char *code, const char *message) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddBoolToObject(root, "ok", false);
    if (operation && operation[0]) cJSON_AddStringToObject(root, "operation", operation);
    cJSON *err = cJSON_AddObjectToObject(root, "error");
    cJSON_AddStringToObject(err, "code", code);
    cJSON_AddStringToObject(err, "message", message);
    return json_print(root);
}

static bool parse_stepper_uri(const char *uri, char *device, size_t dlen, char *axis, size_t alen, char *kind, size_t klen, char *action, size_t xlen) {
    const char *p = "stepper://";
    if (!uri || strncmp(uri, p, strlen(p)) != 0) return false;
    const char *host = uri + strlen(p);
    const char *slash = strchr(host, '/');
    if (!slash) return false;
    snprintf(device, dlen, "%.*s", (int)(slash - host), host);
    char a[24] = {0}, k[24] = {0}, x[48] = {0};
    if (sscanf(slash + 1, "axis/%23[^/]/%23[^/]/%47s", a, k, x) != 3) return false;
    if (strcmp(k, "query") != 0 && strcmp(k, "command") != 0) return false;
    strlcpy(axis, a, alen); strlcpy(kind, k, klen); strlcpy(action, x, xlen);
    return true;
}

static void add_trace(cJSON *root, const char *device, const char *axis, const char *kind, const char *action, bool dry_run) {
    cJSON *trace = cJSON_AddObjectToObject(root, "trace");
    cJSON_AddStringToObject(trace, "runtime", "esp32p4-usb-http-mqtt");
    cJSON_AddStringToObject(trace, "driver", "tic-t249-native-usb");
    cJSON_AddStringToObject(trace, "device", device);
    cJSON_AddStringToObject(trace, "axis", axis);
    cJSON_AddStringToObject(trace, "kind", kind);
    cJSON_AddStringToObject(trace, "action", action);
    cJSON_AddBoolToObject(trace, "dry_run", dry_run);
}

static void add_status(cJSON *result, const tic_usb_status_t *st) {
    cJSON_AddBoolToObject(result, "usb_connected", st->connected);
    cJSON_AddBoolToObject(result, "enabled", st->energized);
    cJSON_AddBoolToObject(result, "position_uncertain", st->position_uncertain);
    cJSON_AddNumberToObject(result, "position_steps", st->current_position);
    cJSON_AddNumberToObject(result, "target_position_steps", st->target_position);
    cJSON_AddNumberToObject(result, "current_velocity_units", st->current_velocity);
    cJSON_AddNumberToObject(result, "error_status", st->error_status);
    cJSON_AddNumberToObject(result, "operation_state", st->operation_state);
    cJSON_AddNumberToObject(result, "vin_mv", st->vin_mv);
}

static esp_err_t apply_motion_limits(cJSON *payload, cJSON *result) {
    int speed = get_int(payload, "speed_sps", 0);
    if (speed > 0) {
        uint32_t units = (uint32_t)clamp64((int64_t)speed * 10000LL, 0, 500000000LL);
        ESP_RETURN_ON_ERROR(tic_usb_set_max_speed(units), TAG, "set max speed failed");
        cJSON_AddNumberToObject(result, "speed_sps", speed);
        cJSON_AddNumberToObject(result, "tic_max_speed_units", units);
    }
    int accel = get_int(payload, "accel_sps2", get_int(payload, "acceleration_sps2", 0));
    if (accel > 0) {
        uint32_t units = (uint32_t)clamp64((int64_t)accel * 100LL, 100, 2147483647LL);
        ESP_RETURN_ON_ERROR(tic_usb_set_max_accel(units), TAG, "set max accel failed");
        cJSON_AddNumberToObject(result, "accel_sps2", accel);
        cJSON_AddNumberToObject(result, "tic_max_accel_units", units);
    }
    return ESP_OK;
}

static char *process_call_json(const char *body) {
    cJSON *in = cJSON_Parse(body);
    if (!in) return make_error("", "bad_json", "invalid JSON");
    const char *uri = get_str(in, "uri", "");
    cJSON *payload = cJSON_GetObjectItem(in, "payload");
    if (!cJSON_IsObject(payload)) payload = cJSON_CreateObject();
    cJSON *context = cJSON_GetObjectItem(in, "context");
    if (!cJSON_IsObject(context)) context = cJSON_CreateObject();

    char device[64], axis[16], kind[16], action[48];
    if (!parse_stepper_uri(uri, device, sizeof(device), axis, sizeof(axis), kind, sizeof(kind), action, sizeof(action))) {
        cJSON_Delete(in);
        return make_error("", "bad_uri", "expected stepper://{device}/axis/{axis}/{query|command}/{action}");
    }
    char operation[80];
    snprintf(operation, sizeof(operation), "stepper.%s", action);
    for (char *p = operation; *p; p++) if (*p == '-') *p = '_';

    bool approved = get_bool(context, "approved", false);
    bool dry_run = get_bool(context, "dry_run", false) || strcmp(get_str(context, "environment", ""), "mock") == 0;
    if (strcmp(kind, "command") == 0 && !approved) {
        cJSON_Delete(in);
        return make_error(operation, "approval_required", "mutating stepper commands require context.approved=true");
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddBoolToObject(root, "ok", true);
    cJSON_AddStringToObject(root, "operation", operation);
    cJSON *result = cJSON_AddObjectToObject(root, "result");
    cJSON_AddStringToObject(result, "device", device);
    cJSON_AddStringToObject(result, "axis", axis);
    cJSON_AddStringToObject(result, "driver", "tic-t249-native-usb");
    cJSON_AddBoolToObject(result, "dry_run", dry_run);
    add_trace(root, device, axis, kind, action, dry_run);

    esp_err_t err = ESP_OK;
    if (strcmp(kind, "query") == 0 && strcmp(action, "status") == 0) {
        tic_usb_status_t st = {0};
        if (dry_run) { st.connected = true; st.energized = true; st.operation_state = 10; }
        else err = tic_usb_get_status(&st);
        if (err == ESP_OK) add_status(result, &st);
    } else if (strcmp(kind, "command") == 0) {
        cJSON_AddBoolToObject(result, "executed", !dry_run);
        if (strcmp(action, "enable") == 0) {
            if (!dry_run) { err = tic_usb_energize(); if (err == ESP_OK) err = tic_usb_exit_safe_start(); }
            cJSON_AddBoolToObject(result, "enabled", true);
        } else if (strcmp(action, "disable") == 0) {
            if (!dry_run) err = tic_usb_deenergize();
            cJSON_AddBoolToObject(result, "enabled", false);
        } else if (strcmp(action, "stop") == 0) {
            if (!dry_run) err = tic_usb_halt_and_hold();
            cJSON_AddBoolToObject(result, "stopped", true);
        } else if (strcmp(action, "home") == 0) {
            const char *dir = get_str(payload, "direction", "fwd");
            bool fwd = strcmp(dir, "rev") != 0;
            if (!dry_run) { err = tic_usb_energize(); if (err == ESP_OK) err = tic_usb_exit_safe_start(); if (err == ESP_OK) err = tic_usb_go_home(fwd); }
            cJSON_AddStringToObject(result, "direction", fwd ? "fwd" : "rev");
        } else if (strcmp(action, "move-absolute") == 0 || strcmp(action, "move-relative") == 0) {
            int target = 0;
            if (strcmp(action, "move-relative") == 0) {
                int steps = get_int(payload, "steps", 0);
                tic_usb_status_t st = {0};
                if (!dry_run) err = tic_usb_get_status(&st);
                target = (dry_run ? 0 : st.current_position) + steps;
                cJSON_AddNumberToObject(result, "relative_steps", steps);
                cJSON_AddNumberToObject(result, "start_position_steps", dry_run ? 0 : st.current_position);
            } else {
                target = get_int(payload, "position", get_int(payload, "target", get_int(payload, "steps", 0)));
            }
            cJSON_AddNumberToObject(result, "target_position_steps", target);
            if (!dry_run && err == ESP_OK) { err = apply_motion_limits(payload, result); if (err == ESP_OK) err = tic_usb_energize(); if (err == ESP_OK) err = tic_usb_exit_safe_start(); if (err == ESP_OK) err = tic_usb_set_target_position(target); }
        } else {
            cJSON_Delete(in); cJSON_Delete(root);
            return make_error(operation, "unsupported_operation", "unsupported stepper command");
        }
    }
    cJSON_Delete(in);
    if (err != ESP_OK) {
        cJSON_Delete(root);
        char msg[96]; snprintf(msg, sizeof(msg), "Tic USB error: %s", esp_err_to_name(err));
        return make_error(operation, "tic_usb_error", msg);
    }
    return json_print(root);
}

static esp_err_t http_options(httpd_req_t *req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type, Authorization");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

static esp_err_t http_call(httpd_req_t *req) {
    char *buf = calloc(1, req->content_len + 1);
    if (!buf) return ESP_ERR_NO_MEM;
    int ret = httpd_req_recv(req, buf, req->content_len);
    if (ret < 0) { free(buf); return ESP_FAIL; }
    char *res = process_call_json(buf);
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, res);
    free(res); free(buf);
    return ESP_OK;
}

static esp_err_t http_root(httpd_req_t *req) {
    const char *html = "<!doctype html><meta charset=utf-8><title>UriTic ESP32-P4</title><h1>UriTic ESP32-P4 USB</h1><p>POST JSON to <code>/uri/call</code>. Use <code>../web/index.html</code> for the full panel.</p>";
    httpd_resp_set_type(req, "text/html");
    httpd_resp_sendstr(req, html);
    return ESP_OK;
}

static void start_http(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = CONFIG_URITIC_HTTP_PORT;
    httpd_handle_t server = NULL;
    ESP_ERROR_CHECK(httpd_start(&server, &config));
    httpd_uri_t root = {.uri="/", .method=HTTP_GET, .handler=http_root};
    httpd_uri_t call = {.uri="/uri/call", .method=HTTP_POST, .handler=http_call};
    httpd_uri_t opts = {.uri="/uri/call", .method=HTTP_OPTIONS, .handler=http_options};
    httpd_register_uri_handler(server, &root);
    httpd_register_uri_handler(server, &call);
    httpd_register_uri_handler(server, &opts);
    ESP_LOGI(TAG, "HTTP /uri/call listening on port %d", CONFIG_URITIC_HTTP_PORT);
}

static char *topic_copy(const char *topic, int len) { char *s = calloc(1, len + 1); if (s) memcpy(s, topic, len); return s; }

static void mqtt_event(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    if (event_id == MQTT_EVENT_CONNECTED) {
        char sub[160]; snprintf(sub, sizeof(sub), "%s/call/#", CONFIG_URITIC_MQTT_BASE);
        esp_mqtt_client_subscribe(s_mqtt, sub, 0);
        ESP_LOGI(TAG, "MQTT subscribed %s", sub);
    } else if (event_id == MQTT_EVENT_DATA) {
        char *topic = topic_copy(event->topic, event->topic_len);
        char *data = topic_copy(event->data, event->data_len);
        if (!topic || !data) { free(topic); free(data); return; }
        char prefix[160]; snprintf(prefix, sizeof(prefix), "%s/call/", CONFIG_URITIC_MQTT_BASE);
        const char *id = strncmp(topic, prefix, strlen(prefix)) == 0 ? topic + strlen(prefix) : "default";
        char resp_topic[192]; snprintf(resp_topic, sizeof(resp_topic), "%s/response/%s", CONFIG_URITIC_MQTT_BASE, id && id[0] ? id : "default");
        char *res = process_call_json(data);
        esp_mqtt_client_publish(s_mqtt, resp_topic, res, 0, 0, 0);
        free(res); free(topic); free(data);
    }
}

static void start_mqtt(void) {
    if (strlen(CONFIG_URITIC_MQTT_BROKER) == 0) return;
    esp_mqtt_client_config_t cfg = {.broker.address.uri = CONFIG_URITIC_MQTT_BROKER};
    s_mqtt = esp_mqtt_client_init(&cfg);
    esp_mqtt_client_register_event(s_mqtt, ESP_EVENT_ANY_ID, mqtt_event, NULL);
    esp_mqtt_client_start(s_mqtt);
}

void app_main(void) {
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(example_connect());
    ESP_ERROR_CHECK(tic_usb_start());
    start_http();
    start_mqtt();
    while (1) vTaskDelay(pdMS_TO_TICKS(1000));
}
