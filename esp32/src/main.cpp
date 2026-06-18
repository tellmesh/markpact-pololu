#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <ArduinoJson.h>
#include <Tic.h>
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
TicI2C tic(URITIC_I2C_ADDRESS);

static bool jsonBool(JsonVariant v, bool def = false) {
  if (v.isNull()) return def;
  if (v.is<bool>()) return v.as<bool>();
  if (v.is<const char*>()) {
    String s = v.as<const char*>();
    s.toLowerCase();
    return s == "true" || s == "1" || s == "yes";
  }
  return def;
}

static String jsonString(JsonVariant v, const char *def = "") {
  if (v.isNull()) return String(def);
  return v.as<String>();
}

static void sendJson(int status, DynamicJsonDocument &out) {
  String body;
  serializeJson(out, body);
  server.send(status, "application/json", body);
}

static void sendError(const char *operation, const char *code, const char *message) {
  DynamicJsonDocument out(1024);
  out["ok"] = false;
  if (operation && operation[0]) out["operation"] = operation;
  JsonObject err = out.createNestedObject("error");
  err["code"] = code;
  err["message"] = message;
  sendJson(200, out);
}

static void addTrace(DynamicJsonDocument &out, const String &device, const String &axis, const String &kind, const String &action, bool dryRun) {
  JsonObject trace = out.createNestedObject("trace");
  trace["driver"] = "tic-t249";
  trace["runtime"] = "esp32-i2c";
  trace["device"] = device;
  trace["axis"] = axis;
  trace["kind"] = kind;
  trace["action"] = action;
  trace["dry_run"] = dryRun;
  trace["i2c_address"] = URITIC_I2C_ADDRESS;
}

static bool parseStepperUri(const String &uri, String &device, String &axis, String &kind, String &action) {
  const String prefix = "stepper://";
  if (!uri.startsWith(prefix)) return false;
  int hostStart = prefix.length();
  int pathStart = uri.indexOf('/', hostStart);
  if (pathStart < 0) return false;
  device = uri.substring(hostStart, pathStart);
  String path = uri.substring(pathStart + 1);
  // expected: axis/{axis}/{query|command}/{action}
  int p1 = path.indexOf('/');
  int p2 = path.indexOf('/', p1 + 1);
  int p3 = path.indexOf('/', p2 + 1);
  if (p1 < 0 || p2 < 0 || p3 < 0) return false;
  if (path.substring(0, p1) != "axis") return false;
  axis = path.substring(p1 + 1, p2);
  kind = path.substring(p2 + 1, p3);
  action = path.substring(p3 + 1);
  return kind == "query" || kind == "command";
}

static int64_t clamp64(int64_t v, int64_t lo, int64_t hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

static void applyMotionLimits(JsonObject payload, JsonObject result) {
  if (payload.containsKey("speed_sps")) {
    int64_t speed = payload["speed_sps"].as<int64_t>();
    if (speed > 0) {
      uint32_t units = (uint32_t)clamp64(speed * 10000LL, 0, 500000000LL);
      tic.setMaxSpeed(units);
      result["speed_sps"] = speed;
      result["tic_max_speed_units"] = units;
    }
  }
  if (payload.containsKey("accel_sps2") || payload.containsKey("acceleration_sps2")) {
    int64_t accel = payload.containsKey("accel_sps2") ? payload["accel_sps2"].as<int64_t>() : payload["acceleration_sps2"].as<int64_t>();
    if (accel > 0) {
      uint32_t units = (uint32_t)clamp64(accel * 100LL, 100, 2147483647LL);
      tic.setMaxAccel(units);
      result["accel_sps2"] = accel;
      result["tic_max_accel_units"] = units;
    }
  }
}

static void handleUriCall() {
  if (server.method() != HTTP_POST) {
    server.send(405, "application/json", "{\"ok\":false,\"error\":{\"code\":\"method_not_allowed\"}}\n");
    return;
  }

  DynamicJsonDocument in(4096);
  DeserializationError jerr = deserializeJson(in, server.arg("plain"));
  if (jerr) {
    sendError("", "bad_json", jerr.c_str());
    return;
  }

  String uri = jsonString(in["uri"]);
  JsonObject payload = in["payload"].is<JsonObject>() ? in["payload"].as<JsonObject>() : in.createNestedObject("payload");
  JsonObject context = in["context"].is<JsonObject>() ? in["context"].as<JsonObject>() : in.createNestedObject("context");

  String device, axis, kind, action;
  if (!parseStepperUri(uri, device, axis, kind, action)) {
    sendError("", "bad_uri", "expected stepper://{device}/axis/{axis}/{query|command}/{action}");
    return;
  }

  String operation = "stepper." + action;
  operation.replace("-", "_");
  bool approved = jsonBool(context["approved"], false);
  bool dryRun = jsonBool(context["dry_run"], false) || jsonString(context["environment"]) == "mock";

  if (kind == "command" && !approved) {
    sendError(operation.c_str(), "approval_required", "mutating stepper commands require context.approved=true");
    return;
  }

  DynamicJsonDocument out(4096);
  out["ok"] = true;
  out["operation"] = operation;
  JsonObject result = out.createNestedObject("result");
  result["device"] = device;
  result["axis"] = axis;
  result["dry_run"] = dryRun;
  result["driver"] = "tic-t249-i2c";
  addTrace(out, device, axis, kind, action, dryRun);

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
    sendJson(200, out);
    return;
  }

  if (kind != "command") {
    sendError(operation.c_str(), "unsupported_operation", "unsupported query");
    return;
  }

  result["executed"] = !dryRun;

  if (action == "enable") {
    if (!dryRun) {
      tic.energize();
      tic.exitSafeStart();
    }
    result["enabled"] = true;
  } else if (action == "disable") {
    if (!dryRun) tic.deenergize();
    result["enabled"] = false;
  } else if (action == "stop") {
    if (!dryRun) tic.haltAndHold();
    result["stopped"] = true;
  } else if (action == "home") {
    String direction = payload.containsKey("direction") ? payload["direction"].as<String>() : "fwd";
    direction.toLowerCase();
    if (direction != "fwd" && direction != "rev") {
      sendError(operation.c_str(), "bad_payload", "home direction must be fwd or rev");
      return;
    }
    if (!dryRun) {
      tic.energize();
      tic.exitSafeStart();
      if (direction == "fwd") tic.goHomeForward(); else tic.goHomeReverse();
    }
    result["homing"] = true;
    result["direction"] = direction;
  } else if (action == "move-absolute") {
    if (!payload.containsKey("position") && !payload.containsKey("target") && !payload.containsKey("steps")) {
      sendError(operation.c_str(), "bad_payload", "move-absolute requires payload.position");
      return;
    }
    int32_t target = payload.containsKey("position") ? payload["position"].as<int32_t>() : (payload.containsKey("target") ? payload["target"].as<int32_t>() : payload["steps"].as<int32_t>());
    result["target_position_steps"] = target;
    if (!dryRun) {
      applyMotionLimits(payload, result);
      tic.energize();
      tic.exitSafeStart();
      tic.setTargetPosition(target);
    }
  } else if (action == "move-relative") {
    if (!payload.containsKey("steps")) {
      sendError(operation.c_str(), "bad_payload", "move-relative requires payload.steps");
      return;
    }
    int32_t steps = payload["steps"].as<int32_t>();
    int32_t current = dryRun ? 0 : tic.getCurrentPosition();
    int32_t target = current + steps;
    result["relative_steps"] = steps;
    result["start_position_steps"] = current;
    result["target_position_steps"] = target;
    if (!dryRun) {
      applyMotionLimits(payload, result);
      tic.energize();
      tic.exitSafeStart();
      tic.setTargetPosition(target);
    }
  } else {
    sendError(operation.c_str(), "unsupported_operation", "unsupported stepper command");
    return;
  }

  result["last_comm_error"] = dryRun ? 0 : tic.getLastError();
  sendJson(200, out);
}

static void setupWiFi() {
  if (String(WIFI_SSID).length() > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting WiFi");
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
      delay(300);
      Serial.print(".");
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("WiFi IP: ");
      Serial.println(WiFi.localIP());
      return;
    }
  }
  WiFi.mode(WIFI_AP);
  WiFi.softAP("uritic-esp32");
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Wire.begin(URITIC_I2C_SDA, URITIC_I2C_SCL);
  tic.setProduct(TicProduct::T249);
  setupWiFi();

  server.on("/healthz", HTTP_GET, []() {
    server.send(200, "application/json", "{\"ok\":true,\"service\":\"uritic-esp32\",\"driver\":\"pololu-tic-t249\",\"transport\":\"i2c\"}\n");
  });
  server.on("/uri/call", HTTP_POST, handleUriCall);
  server.begin();
  Serial.printf("uritic-esp32 listening on /uri/call port %d, I2C address %d\n", URITIC_HTTP_PORT, URITIC_I2C_ADDRESS);
}

void loop() {
  server.handleClient();
  delay(2);
}
