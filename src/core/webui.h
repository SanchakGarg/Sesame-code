#pragma once

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

// ============================================================
// WiFi Settings
// ============================================================
#define WIFI_SSID "Makerspace"
#define WIFI_PASS "testbricks"

// ============================================================
// Shared state from main.cpp
// ============================================================
extern String currentStatus;
extern String lastCommand;
extern bool   isBusy;
extern String pendingCommand;
extern volatile int pendingServoIdx;
extern volatile int pendingServoAng;
extern String pendingPlayFrames;
extern bool   pendingIsLoop;

// ============================================================
// Web Server
// ============================================================
AsyncWebServer server(80);

// Add CORS headers — required so the external website can call us
void cors(AsyncWebServerResponse* r) {
    r->addHeader("Access-Control-Allow-Origin",  "*");
    r->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    r->addHeader("Access-Control-Allow-Headers", "Content-Type");
}

void sendOK(AsyncWebServerRequest* req) {
    auto* r = req->beginResponse(200, "text/plain", "OK");
    cors(r); req->send(r);
}

// ============================================================
// Body accumulator for /play and /loop
// ============================================================
static String bodyBuffer = "";

void handlePlayBody(AsyncWebServerRequest* req,
                    uint8_t* data, size_t len, size_t index, size_t total,
                    bool loopMode) {
    if (index == 0) bodyBuffer = "";
    bodyBuffer += String((char*)data, len);
    if (index + len == total) {
        // Full body received — queue it
        pendingPlayFrames = bodyBuffer;
        pendingIsLoop     = loopMode;
        bodyBuffer        = "";
        sendOK(req);
    }
}

// ============================================================
// Setup
// ============================================================
void setupWebServer()
{
    // --- WiFi ---
    WiFi.disconnect(true);
    delay(100);
    WiFi.mode(WIFI_STA);
    WiFi.setHostname("SesameBot");
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    Serial.print("Connecting to WiFi ");
    Serial.print(WIFI_SSID);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(500); Serial.print("."); attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi connected! IP: " + WiFi.localIP().toString());
    } else {
        Serial.println("\nFalling back to AP mode.");
        WiFi.mode(WIFI_AP);
        WiFi.softAP("SesameBot", "sesame123");
        Serial.println("AP IP: " + WiFi.softAPIP().toString());
    }

    // --- CORS preflight handler ---
    server.onNotFound([](AsyncWebServerRequest* req) {
        if (req->method() == HTTP_OPTIONS) {
            auto* r = req->beginResponse(204);
            cors(r); req->send(r);
        } else {
            req->send(404, "text/plain", "Not found");
        }
    });

    // --- Root: minimal info page ---
    server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
        String ip = WiFi.localIP().toString();
        if (WiFi.getMode() == WIFI_MODE_AP) ip = WiFi.softAPIP().toString();
        String html = "<!DOCTYPE html><html><body style='font-family:monospace;"
                      "background:#111;color:#0f0;padding:40px;text-align:center'>"
                      "<h1>&#128375; SESAME ONLINE</h1>"
                      "<p>IP: <b>" + ip + "</b></p>"
                      "<p>Open the Sesame Controller in your browser and enter this IP.</p>"
                      "</body></html>";
        auto* r = req->beginResponse(200, "text/html", html);
        cors(r); req->send(r);
    });

    // --- Status ---
    server.on("/status", HTTP_GET, [](AsyncWebServerRequest* req) {
        DynamicJsonDocument doc(256);
        doc["busy"]   = isBusy;
        doc["status"] = currentStatus;
        doc["last"]   = lastCommand;
        JsonArray a = doc.createNestedArray("angles");
        for (int i = 0; i < 8; i++) a.add(currentAngles[i]);
        String json; serializeJson(doc, json);
        auto* r = req->beginResponse(200, "application/json", json);
        cors(r); req->send(r);
    });

    // --- Single servo (queued, non-blocking) ---
    server.on("/servo", HTTP_GET, [](AsyncWebServerRequest* req) {
        if (req->hasParam("i") && req->hasParam("a")) {
            pendingServoIdx = req->getParam("i")->value().toInt();
            pendingServoAng = req->getParam("a")->value().toInt();
        }
        sendOK(req);
    });

    // --- Built-in commands: home, x ---
    server.on("/cmd", HTTP_GET, [](AsyncWebServerRequest* req) {
        if (req->hasParam("c")) {
            String c = req->getParam("c")->value();
            if (c == "stop" || !isBusy) pendingCommand = c;
        }
        sendOK(req);
    });

    // --- Stop (always allowed) ---
    server.on("/stop", HTTP_GET, [](AsyncWebServerRequest* req) {
        pendingCommand = "stop";
        sendOK(req);
    });

    // --- Play frames once ---
    server.on("/play", HTTP_POST,
        [](AsyncWebServerRequest* req) {},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* d, size_t len, size_t idx, size_t total) {
            handlePlayBody(req, d, len, idx, total, false);
        }
    );

    // --- Play frames on loop ---
    server.on("/loop", HTTP_POST,
        [](AsyncWebServerRequest* req) {},
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* d, size_t len, size_t idx, size_t total) {
            handlePlayBody(req, d, len, idx, total, true);
        }
    );

    server.begin();
    Serial.println("Web server started.");
}
