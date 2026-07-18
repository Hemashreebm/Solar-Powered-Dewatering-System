#pragma once
// ============================================================
// web.h — ESPAsyncWebServer + WebSocket Interface
// ============================================================
#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include "utilities.h"

class WebModule {
public:
    WebModule();

    // Call once in setup() — starts AP+STA + server
    bool begin();

    // Connect to home WiFi (STA mode)
    void connectSTA();

    // Push telemetry to Firebase Realtime Database via HTTPS
    void pushToFirebase();

    // Broadcast telemetry JSON to all WS clients — call every INTERVAL_WS_BROADCAST
    void broadcastTelemetry();

    // Broadcast a single event JSON to all clients
    void broadcastEvent(LogLevel level, const char* msg);

    // Number of connected WebSocket clients
    uint8_t clientCount() const;

    // Access server for adding custom routes
    AsyncWebServer& server() { return _server; }

private:
    // WebSocket event handler
    static void onWsEvent(AsyncWebSocket* server,
                          AsyncWebSocketClient* client,
                          AwsEventType type,
                          void* arg,
                          uint8_t* data,
                          size_t len);

    // Parse incoming WebSocket message (settings / control)
    static void handleWsMessage(uint8_t* data, size_t len);

    // Build full telemetry JSON into the supplied buffer
    static void buildTelemetryJson(char* buf, size_t bufLen);

    // Set up HTTP routes
    void setupRoutes();

    AsyncWebServer  _server;
    AsyncWebSocket  _ws;
    bool            _ready;
    bool            _staConnected;
};

extern WebModule WebApp;
