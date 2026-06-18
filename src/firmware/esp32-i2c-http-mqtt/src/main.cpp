#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <Tic.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <ESPmDNS.h>
#include "secrets.h"

#ifndef URITIC_HTTP_PORT
#define URITIC_HTTP_PORT 8791
#endif
#ifndef URITIC_I2C_SDA
#define URITIC_I2C_SDA 21
#endif
#ifndef URITIC_I2C_SCL
#define URITIC_I2C_SCL 22
#endif
#ifndef URITIC_I2C_ADDRESS
#define URITIC_I2C_ADDRESS 14
#endif

WebServer server(URITIC_HTTP_PORT);
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
TicI2C tic(URITIC_I2C_ADDRESS);

static bool jsonBool(JsonVariantConst v, bool def = false) {
  if (v.isNull()) return def;
  if (v.is<bool>()) return v.as<bool>();
  if (v.is<const char*>()) {
    String s = v.as<const char*>();
    s.toLowerCase();
    return s == "true" || s == "1" || s == "yes";
  }
  return def;
}

static String jsonString(JsonVariantConst v, const char* def = "") {
  if (v.isNull()) return String(def);
  if (v.is<const char*>()) return String(v.as<const char*>());
  String out;
  serializeJson(v, out);
  return out;
}

static bool parseStepperUri(const String& uri, String& device, String& axis, String& kind, String& action) {
  if (!uri.startsWith("stepper://")) return false;
  String rest = uri.substring(strlen("stepper://"));
  int slash = rest.indexOf('/');
  if (slash < 0) return false;
  device = rest.substring(0, slash);
  String path = rest.substring(slash + 1);
  int p1 = path.indexOf('/');
  int p2 = path.indexOf('/', p1 + 1);
  int p3 = path.indexOf('/', p2 + 1);
  if (p1 < 0 || p2 < 0 || p3 < 0) return false;
  if (path.substring(0, p1) != "axis") return false;
  axis = path.substring(p1 + 1, p2);
  kind = path.substring(p2 + 1, p3);
  action = path.substring(p3 + 1);
  return (kind == "query" || kind == "command") && action.length() > 0;
}

static int32_t clamp32(int64_t v, int32_t lo, int32_t hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return (int32_t)v;
}

static void addError(JsonDocument& out, const char* operation, const char* code, const char* message) {
  out.clear();
  out["ok"] = false;
  if (operation && strlen(operation)) out["operation"] = operation;
  JsonObject e = out["error"].to<JsonObject>();
  e["code"] = code;
  e["message"] = message;
}

static void applyMotionLimits(JsonObjectConst payload, JsonObject result) {
  if (payload["speed_sps"].is<int>()) {
    int32_t speed = payload["speed_sps"].as<int32_t>();
    int32_t ticUnits = clamp32((int64_t)speed * 10000LL, 0, 500000000);
    result["speed_sps"] = speed;
    result["tic_max_speed_units"] = ticUnits;
    tic.setMaxSpeed((uint32_t)ticUnits);
  }
  if (payload["accel_sps2"].is<int>() || payload["acceleration_sps2"].is<int>()) {
    int32_t accel = payload["accel_sps2"].is<int>() ? payload["accel_sps2"].as<int32_t>() : payload["acceleration_sps2"].as<int32_t>();
    int32_t ticUnits = clamp32((int64_t)accel * 100LL, 100, 2147483647);
    result["accel_sps2"] = accel;
    result["tic_max_accel_units"] = ticUnits;
    tic.setMaxAccel((uint32_t)ticUnits);
  }
}

static String handleUriCallJson(const String& body, const char* transport) {
  JsonDocument in;
  JsonDocument out;
  DeserializationError jerr = deserializeJson(in, body);
  if (jerr) {
    addError(out, "", "bad_json", jerr.c_str());
    String s; serializeJson(out, s); return s;
  }

  String uri = jsonString(in["uri"]);
  JsonObject payload = in["payload"].is<JsonObject>() ? in["payload"].as<JsonObject>() : in["payload"].to<JsonObject>();
  JsonObject context = in["context"].is<JsonObject>() ? in["context"].as<JsonObject>() : in["context"].to<JsonObject>();

  String device, axis, kind, action;
  if (!parseStepperUri(uri, device, axis, kind, action)) {
    addError(out, "", "bad_uri", "expected stepper://{device}/axis/{axis}/{query|command}/{action}");
    String s; serializeJson(out, s); return s;
  }

  String operation = "stepper." + action;
  operation.replace("-", "_");
  bool approved = jsonBool(context["approved"], false);
  bool dryRun = jsonBool(context["dry_run"], false) || jsonString(context["environment"]) == "mock";

  if (kind == "command" && !approved) {
    addError(out, operation.c_str(), "approval_required", "mutating stepper commands require context.approved=true");
    String s; serializeJson(out, s); return s;
  }

  out["ok"] = true;
  out["operation"] = operation;
  JsonObject result = out["result"].to<JsonObject>();
  result["device"] = device;
  result["axis"] = axis;
  result["dry_run"] = dryRun;
  result["driver"] = "tic-t249-i2c";
  JsonObject trace = out["trace"].to<JsonObject>();
  trace["runtime"] = "esp32-i2c-http-mqtt";
  trace["transport"] = transport;
  trace["kind"] = kind;
  trace["action"] = action;

  if (kind == "query" && action == "status") {
    if (dryRun) {
      result["enabled"] = true;
      result["position_steps"] = 0;
      result["mock"] = true;
    } else {
      result["enabled"] = tic.getEnergized();
      result["position_uncertain"] = tic.getPositionUncertain();
      result["position_steps"] = tic.getCurrentPosition();
      result["target_position_steps"] = tic.getTargetPosition();
      result["current_velocity_units"] = tic.getCurrentVelocity();
      result["error_status"] = tic.getErrorStatus();
      result["operation_state"] = (uint8_t)tic.getOperationState();
      result["last_comm_error"] = tic.getLastError();
    }
    String s; serializeJson(out, s); return s;
  }

  if (kind != "command") {
    addError(out, operation.c_str(), "unsupported_operation", "unsupported query");
    String s; serializeJson(out, s); return s;
  }

  result["executed"] = !dryRun;

  if (action == "enable") {
    if (!dryRun) { tic.energize(); tic.exitSafeStart(); }
    result["enabled"] = true;
  } else if (action == "disable") {
    if (!dryRun) tic.deenergize();
    result["enabled"] = false;
  } else if (action == "stop") {
    if (!dryRun) tic.haltAndHold();
    result["stopped"] = true;
  } else if (action == "home") {
    String direction = payload["direction"].is<const char*>() ? payload["direction"].as<String>() : "fwd";
    direction.toLowerCase();
    if (direction != "fwd" && direction != "rev") {
      addError(out, operation.c_str(), "bad_payload", "home direction must be fwd or rev");
      String s; serializeJson(out, s); return s;
    }
    if (!dryRun) { tic.energize(); tic.exitSafeStart(); if (direction == "fwd") tic.goHomeForward(); else tic.goHomeReverse(); }
    result["homing"] = true;
    result["direction"] = direction;
  } else if (action == "move-absolute") {
    if (!payload["position"].is<int>() && !payload["target"].is<int>() && !payload["steps"].is<int>()) {
      addError(out, operation.c_str(), "bad_payload", "move-absolute requires payload.position");
      String s; serializeJson(out, s); return s;
    }
    int32_t target = payload["position"].is<int>() ? payload["position"].as<int32_t>() : (payload["target"].is<int>() ? payload["target"].as<int32_t>() : payload["steps"].as<int32_t>());
    result["target_position_steps"] = target;
    if (!dryRun) { applyMotionLimits(payload, result); tic.energize(); tic.exitSafeStart(); tic.setTargetPosition(target); }
  } else if (action == "move-relative") {
    if (!payload["steps"].is<int>()) {
      addError(out, operation.c_str(), "bad_payload", "move-relative requires payload.steps");
      String s; serializeJson(out, s); return s;
    }
    int32_t steps = payload["steps"].as<int32_t>();
    int32_t current = dryRun ? 0 : tic.getCurrentPosition();
    int32_t target = current + steps;
    result["relative_steps"] = steps;
    result["start_position_steps"] = current;
    result["target_position_steps"] = target;
    if (!dryRun) { applyMotionLimits(payload, result); tic.energize(); tic.exitSafeStart(); tic.setTargetPosition(target); }
  } else {
    addError(out, operation.c_str(), "unsupported_operation", "unsupported stepper command");
    String s; serializeJson(out, s); return s;
  }

  result["last_comm_error"] = dryRun ? 0 : tic.getLastError();
  String s; serializeJson(out, s); return s;
}

static void sendCors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type,Authorization");
}

static void handleHttpCall() {
  sendCors();
  if (server.method() == HTTP_OPTIONS) { server.send(204); return; }
  if (server.method() != HTTP_POST) { server.send(405, "application/json", "{\"ok\":false,\"error\":{\"code\":\"method_not_allowed\"}}"); return; }
  String result = handleUriCallJson(server.arg("plain"), "http");
  server.send(200, "application/json", result);
}

static String htmlPage() {
  return F("<!doctype html><html><body><h1>UriTic ESP32</h1><p>POST /uri/call or use the web panel from the repo.</p></body></html>");
}

static void setupWiFi() {
  if (String(WIFI_SSID).length() > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting WiFi");
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) { delay(300); Serial.print("."); }
    Serial.println();
  }
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD);
    Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());
  } else {
    Serial.print("STA IP: "); Serial.println(WiFi.localIP());
    if (String(MDNS_NAME).length() > 0 && MDNS.begin(MDNS_NAME)) {
      MDNS.addService("http", "tcp", URITIC_HTTP_PORT);
    }
  }
}

static void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String t(topic);
  String base(MQTT_BASE);
  String prefix = base + "/call/";
  if (!t.startsWith(prefix)) return;
  String id = t.substring(prefix.length());
  String body;
  body.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) body += (char)payload[i];
  String result = handleUriCallJson(body, "mqtt");
  String reply = base + "/response/" + id;
  mqtt.publish(reply.c_str(), result.c_str());
}

static void ensureMqtt() {
  if (String(MQTT_HOST).length() == 0 || WiFi.status() != WL_CONNECTED) return;
  if (mqtt.connected()) return;
  String clientId = String("uritic-esp32-") + String((uint32_t)ESP.getEfuseMac(), HEX);
  if (mqtt.connect(clientId.c_str())) {
    String sub = String(MQTT_BASE) + "/call/+";
    mqtt.subscribe(sub.c_str());
    Serial.print("MQTT subscribed: "); Serial.println(sub);
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Wire.begin(URITIC_I2C_SDA, URITIC_I2C_SCL);
  setupWiFi();
  server.on("/", HTTP_GET, [](){ server.send(200, "text/html", htmlPage()); });
  server.on("/healthz", HTTP_GET, [](){ sendCors(); server.send(200, "application/json", "{\"ok\":true,\"service\":\"uritic-esp32\",\"transport\":\"http-mqtt-i2c\"}"); });
  server.on("/uri/call", HTTP_OPTIONS, handleHttpCall);
  server.on("/uri/call", HTTP_POST, handleHttpCall);
  server.begin();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
}

void loop() {
  server.handleClient();
  ensureMqtt();
  mqtt.loop();
}
