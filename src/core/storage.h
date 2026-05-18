#ifndef STORAGE_H
#define STORAGE_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include "robot.h"

extern String pendingCommand;

#define FRAMES_BUF 8192

// Play a raw JSON frames array string: [[R1,R2,L1,L2,R3,R4,L3,L4,delayMs],...]
inline void playFramesFromJson(const String& framesJson) {
    DynamicJsonDocument doc(FRAMES_BUF);
    auto err = deserializeJson(doc, framesJson);
    if (err || !doc.is<JsonArray>()) {
        Serial.println("playFramesFromJson: bad JSON - " + String(err.c_str()));
        return;
    }
    JsonArray frames = doc.as<JsonArray>();
    for (JsonVariant frame : frames) {
        if (pendingCommand == "stop") return;
        JsonArray arr = frame.as<JsonArray>();
        if (!arr || arr.size() < 9) continue;
        int angles[8];
        for (int i = 0; i < 8; i++) angles[i] = arr[i] | 90;
        int delayMs = arr[8] | 300;
        playFrame(angles, 0);
        int elapsed = 0;
        while (elapsed < delayMs) {
            if (pendingCommand == "stop") return;
            delay(10);
            elapsed += 10;
        }
    }
}

#endif
