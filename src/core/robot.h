#pragma once

#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>
#include <Preferences.h>

// ============================================================
// PCA9685 SETTINGS (MG90S servo specifications)
// ============================================================
#define SERVO_FREQ 50     // Hz (20ms period)
#define SERVO_MIN 102     // 0.5ms pulse = 0 degrees  (MG90S full range)
#define SERVO_MAX 512     // 2.5ms pulse = 180 degrees (MG90S full range)
#define PCA9685_ADDR 0x40 // default I2C address

// ============================================================
// CHANNEL MAPPING
// The value of each variable = the PCA9685 channel it is on.
// Change these if you rewire anything.
// ============================================================
extern int R1; // front-right body
extern int R2; // back-right  body
extern int L1; // front-left  body
extern int L2; // back-left   body
extern int R3; // back-right  foot
extern int R4; // front-right foot
extern int L3; // back-left   foot
extern int L4; // front-left  foot

// Tracks current state
extern int currentAngles[8];

// ============================================================
// GLOBAL PCA9685 OBJECT
// ============================================================
extern Adafruit_PWMServoDriver pwm;
extern Preferences prefs;

// ============================================================
// HELPERS
// ============================================================
void initRobot();
void setServo(int channel, int angle);
void playFrame(int angles[8], int delayMs);
void setJointAngle(int index, int angle);
void goHome();
void disengageServos();
void wiggleServo(int channel);

void loadChannelMapping();
void saveChannelMapping();
void remapJointChannel(String jointName, int newCh);

// ============================================================
// ANIMATIONS
// ============================================================