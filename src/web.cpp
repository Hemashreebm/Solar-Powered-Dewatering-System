// ============================================================
// web.cpp — ESPAsyncWebServer + WebSocket + Firebase Push
// v1.1: AP+STA WiFi mode, Firebase HTTPS REST push every 10s
// ============================================================
#include "web.h"
#include "relay.h"
#include "config.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_task_wdt.h>

// Global instance
WebModule WebApp;

WebModule::WebModule()
    : _server(80)
    , _ws("/ws")
    , _ready(false)
    , _staConnected(false)
{}

// ─── WiFi AP + STA setup ────────────────────────────────────
bool WebModule::begin() {
    // ── Access Point (always ON for local dashboard) ────────
    IPAddress apIP, gateway, subnet;
    apIP.fromString(WIFI_AP_IP);
    gateway.fromString(WIFI_AP_GATEWAY);
    subnet.fromString(WIFI_AP_SUBNET);

    // AP+STA mode — both run concurrently
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(apIP, gateway, subnet);

    if (!WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD, WIFI_AP_CHANNEL, 0, WIFI_AP_MAX_CONN)) {
        gLog.add(LOG_ERROR, "Web: Wi-Fi AP start FAILED");
        return false;
    }
    snprintf(gState.wifiIp, sizeof(gState.wifiIp), "%s", WIFI_AP_IP);
    gLog.add(LOG_INFO, "Web: AP started → " WIFI_AP_SSID " / http://" WIFI_AP_IP);

    // ── Station (connect to home router for Firebase) ───────
    if (WIFI_STA_ENABLED) {
        connectSTA();
    }

    // ── SPIFFS ─────────────────────────────────────────────
    if (!SPIFFS.begin(true)) {
        gLog.add(LOG_ERROR, "Web: SPIFFS mount FAILED — run uploadfs");
    } else {
        gLog.add(LOG_INFO, "Web: SPIFFS mounted OK");
    }

    setupRoutes();

    _ws.onEvent(onWsEvent);
    _server.addHandler(&_ws);
    _server.begin();
    _ready = true;

    gLog.add(LOG_INFO, "Web: HTTP + WebSocket server started on :80");
    return true;
}

// ─── Connect to home WiFi (STA mode) ────────────────────────
void WebModule::connectSTA() {
    Serial.printf("[WiFi-STA] Connecting to '%s'...\n", WIFI_STA_SSID);
    WiFi.begin(WIFI_STA_SSID, WIFI_STA_PASSWORD);

    uint32_t t = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - t) < WIFI_STA_TIMEOUT_MS) {
        esp_task_wdt_reset(); // Feed the watchdog timer
        delay(500);
        Serial.print('.');
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        _staConnected = true;
        char msg[80];
        snprintf(msg, sizeof(msg), "Web: STA connected → %s", WiFi.localIP().toString().c_str());
        gLog.add(LOG_INFO, msg);
        Serial.printf("[WiFi-STA] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        _staConnected = false;
        gLog.add(LOG_WARN, "Web: STA connection FAILED — Firebase push disabled");
        Serial.println("[WiFi-STA] FAILED — check SSID/Password in config.h");
    }
}

// ─── Firebase HTTPS push ─────────────────────────────────────
void WebModule::pushToFirebase() {
    if (!FIREBASE_ENABLED) return;
    if (WiFi.status() != WL_CONNECTED) {
        // Try to reconnect quietly
        if (WIFI_STA_ENABLED) connectSTA();
        return;
    }

    // Build JSON payload
    char jsonBuf[1024];
    buildTelemetryJson(jsonBuf, sizeof(jsonBuf));

    // Insert timestamp
    StaticJsonDocument<1100> doc;
    deserializeJson(doc, jsonBuf);
    doc["data"]["timestamp"] = millis();

    String body;
    serializeJson(doc["data"], body);

    // HTTPS PUT to Firebase REST API
    // URL: https://<HOST>/telemetry.json?auth=<SECRET>
    String url = String("https://") + FIREBASE_HOST + "/telemetry.json?auth=" + FIREBASE_SECRET;

    WiFiClientSecure client;
    client.setInsecure();  // Skip cert verification (acceptable for IoT sensor data)

    HTTPClient http;
    if (!http.begin(client, url)) {
        gLog.add(LOG_WARN, "Firebase: HTTP begin failed");
        return;
    }

    http.addHeader("Content-Type", "application/json");
    http.setTimeout(8000);

    int code = http.PUT(body);
    http.end();

    if (code == 200 || code == 204) {
        gLog.add(LOG_INFO, "Firebase: Data pushed OK");
        Serial.printf("[Firebase] PUT OK (HTTP %d)\n", code);
    } else {
        char msg[60];
        snprintf(msg, sizeof(msg), "Firebase: Push failed HTTP=%d", code);
        gLog.add(LOG_WARN, msg);
        Serial.printf("[Firebase] FAILED HTTP=%d — check FIREBASE_HOST/SECRET in config.h\n", code);
    }

    // Pull configuration (phone number) from Firebase to sync cloud updates
    String configUrl = String("https://") + FIREBASE_HOST + "/config/phone.json?auth=" + FIREBASE_SECRET;
    if (http.begin(client, configUrl)) {
        http.setTimeout(5000);
        int rCode = http.GET();
        if (rCode == 200) {
            String val = http.getString();
            // Strip quotes around string value from Firebase REST API
            if (val.startsWith("\"") && val.endsWith("\"")) {
                val = val.substring(1, val.length() - 1);
            }
            if (val.length() >= 8 && val.length() <= 15 && val != gState.smsPhoneNumber) {
                Utils::savePhoneNumber(val.c_str());
            }
        }
        http.end();
    }
}

// ─── HTTP Routes ─────────────────────────────────────────────
void WebModule::setupRoutes() {
    _server.serveStatic("/", SPIFFS, "/").setDefaultFile("index.html");

    _server.on("/api/telemetry", HTTP_GET, [](AsyncWebServerRequest* req) {
        char buf[1024];
        WebModule::buildTelemetryJson(buf, sizeof(buf));
        req->send(200, "application/json", buf);
    });

    _server.on("/api/logs", HTTP_GET, [](AsyncWebServerRequest* req) {
        StaticJsonDocument<4096> doc;
        JsonArray arr = doc.createNestedArray("events");
        gLog.fillJson(arr);
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    _server.on("/api/info", HTTP_GET, [](AsyncWebServerRequest* req) {
        StaticJsonDocument<256> doc;
        doc["firmware"]    = FIRMWARE_VERSION;
        doc["hardware"]    = HARDWARE_VERSION;
        doc["apSsid"]      = WIFI_AP_SSID;
        doc["apIp"]        = WIFI_AP_IP;
        doc["staIp"]       = WiFi.localIP().toString();
        doc["staConnected"]= (WiFi.status() == WL_CONNECTED);
        doc["freeHeap"]    = ESP.getFreeHeap();
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    _server.on("/api/config", HTTP_POST, [](AsyncWebServerRequest* req) {
        if (req->hasParam("phone")) {
            String phone = req->getParam("phone")->value();
            if (phone.length() > 0) {
                Utils::savePhoneNumber(phone.c_str());
                req->send(200, "application/json", "{\"status\":\"ok\"}");
                return;
            }
        }
        req->send(400, "application/json", "{\"status\":\"error\",\"message\":\"missing phone parameter\"}");
    });

    _server.onNotFound([](AsyncWebServerRequest* req) {
        req->send(404, "text/plain", "Not found");
    });
}

// ─── Build JSON payload ──────────────────────────────────────
void WebModule::buildTelemetryJson(char* buf, size_t bufLen) {
    StaticJsonDocument<1024> doc;
    doc["type"] = "telemetry";
    JsonObject d = doc.createNestedObject("data");

    d["waterLevelPct"]  = serialized(String(gState.waterLevelPct, 1));
    d["distanceCm"]     = serialized(String(gState.distanceCm, 1));
    d["floatTriggered"] = gState.floatTriggered;
    d["sensorFault"]    = gState.sensorFault;
    d["batteryVoltage"] = serialized(String(gState.batteryVoltage, 2));
    d["batteryPct"]     = gState.batteryPct;
    d["isCharging"]     = gState.isCharging;
    d["solarVoltage"]   = serialized(String(gState.solarVoltage, 1));
    d["pumpOn"]         = gState.pumpOn;
    d["relayOn"]        = gState.relayOn;
    d["manualMode"]     = gState.manualMode;
    d["pumpTimedOut"]   = gState.pumpTimedOut;
    d["simReady"]       = gState.simReady;
    d["signalQuality"]  = gState.signalQuality;
    d["signalBars"]     = gState.signalBars;
    d["smsSentCount"]   = gState.smsSentCount;
    d["lastSms"]        = gState.lastSms;
    d["greenLed"]       = gState.greenLedOn;
    d["redLed"]         = gState.redLedOn;
    d["buzzerOn"]       = gState.buzzerOn;
    d["uptime"]         = gState.uptime;
    d["freeHeap"]       = ESP.getFreeHeap();
    d["staConnected"]   = (WiFi.status() == WL_CONNECTED);
    d["smsPhoneNumber"] = gState.smsPhoneNumber;

    serializeJson(doc, buf, bufLen);
}

// ─── Broadcast WS telemetry ──────────────────────────────────
void WebModule::broadcastTelemetry() {
    if (!_ready || _ws.count() == 0) return;
    _ws.cleanupClients();
    char buf[1024];
    buildTelemetryJson(buf, sizeof(buf));
    _ws.textAll(buf);
}

void WebModule::broadcastEvent(LogLevel level, const char* msg) {
    if (!_ready || _ws.count() == 0) return;
    StaticJsonDocument<256> doc;
    doc["type"]  = "event";
    doc["level"] = Utils::logLevelStr(level);
    doc["msg"]   = msg;
    doc["ts"]    = millis();
    char buf[256];
    serializeJson(doc, buf, sizeof(buf));
    _ws.textAll(buf);
}

uint8_t WebModule::clientCount() const { return (uint8_t)_ws.count(); }

// ─── WebSocket message handler ───────────────────────────────
void WebModule::handleWsMessage(uint8_t* data, size_t len) {
    StaticJsonDocument<512> doc;
    if (deserializeJson(doc, data, len)) return;

    const char* type   = doc["type"] | "";
    const char* action = doc["action"] | "";

    if (strcmp(type, "control") == 0) {
        if      (strcmp(action, "pumpOn")    == 0) { gState.manualMode = true;  Relay.pumpOn("Web"); }
        else if (strcmp(action, "pumpOff")   == 0) { gState.manualMode = true;  Relay.pumpOff("Web"); }
        else if (strcmp(action, "setAuto")   == 0) { gState.manualMode = false; gLog.add(LOG_INFO, "Mode: AUTO"); }
        else if (strcmp(action, "setManual") == 0) { gState.manualMode = true;  gLog.add(LOG_INFO, "Mode: MANUAL"); }
    } else if (strcmp(type, "config") == 0) {
        if (doc.containsKey("phone")) {
            const char* phone = doc["phone"] | "";
            if (strlen(phone) > 0) {
                Utils::savePhoneNumber(phone);
            }
        }
    }
}

// ─── WebSocket event handler ─────────────────────────────────
void WebModule::onWsEvent(AsyncWebSocket* server,
                          AsyncWebSocketClient* client,
                          AwsEventType type,
                          void* arg, uint8_t* data, size_t len)
{
    switch (type) {
        case WS_EVT_CONNECT:
            gLog.add(LOG_INFO, (String("WS: Client #") + client->id() + " connected").c_str());
            { char buf[1024]; buildTelemetryJson(buf, sizeof(buf)); client->text(buf); }
            break;
        case WS_EVT_DISCONNECT:
            gLog.add(LOG_INFO, (String("WS: Client #") + client->id() + " disconnected").c_str());
            break;
        case WS_EVT_DATA: {
            AwsFrameInfo* info = (AwsFrameInfo*)arg;
            if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)
                handleWsMessage(data, len);
            break;
        }
        case WS_EVT_ERROR:
            gLog.add(LOG_ERROR, "WS: Client error");
            break;
        default: break;
    }
}
