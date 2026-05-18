#pragma once
#include <Arduino.h>
#include "core/robot.h"

// =========================================================================================
// S E S A M E   C U S T O M   A N I M A T I O N S
// =========================================================================================
//
// Write your hardcoded animations here as arrays.
// Trigger them by typing the command name in the Serial Monitor (115200 baud).
//
// --- FRAME FORMAT ---
// Each frame: { R1, R2, L1, L2,  R3, R4, L3, L4,  delayMs }
//
// --- JOINT ROLES ---
//   Body (R1 R2 L1 L2) → swing legs forward / backward (horizontal)
//   Foot (R3 R4 L3 L4) → lift / push legs (vertical)
//
// --- HOME POSE (Flat X) ---
//   { 90, 90, 90, 90,  90, 90, 90, 90,  500 }
//
// --- BUILT-IN SERIAL COMMANDS (handled in main.cpp) ---
//   <ch> <angle>              → set PCA9685 channel 0-15 to angle 0-180  (e.g. 2 90)
//   <ch> <a> <ch> <a> ...     → set multiple channels at once  (e.g. 2 90 5 45)
//   home   → go to home pose
//   x      → all servos to 90°
//   stop   → stop any running animation/loop
//   disengage → cut PWM, servos go limp
//   angles → print current servo angles
//   help   → show all serial commands
//   r1 r2 l1 l2 r3 r4 l3 l4  → wiggle that specific servo to test it
//
// --- HOW TO ADD YOUR OWN ---
//   1. Define an array below (see example)
//   2. Add an  if (cmd == "yourname") { ... }  block in playHardcodedAnimation()
//   3. Open Serial Monitor, type your command, press Enter
// =========================================================================================

// ─── YOUR ANIMATIONS ────────────────────────────────────────────────────────────────────
// Add new arrays here. Format: const int NAME[][9] = { {R1,R2,L1,L2,R3,R4,L3,L4,delay}, ... };

const int example_dance[][9] = {
    // Dip down
    {90, 90, 90, 90, 60, 60, 60, 120, 300},
    // Spring up
    {90, 90, 90, 90, 160, 160, 160, 20, 300},
    // Back home
    {90, 90, 90, 90, 90, 90, 90, 90, 400},
};

// ─── TROT WALK ──────────────────────────────────────────────────────────────────────────
// Frame format: { R1, R2, L1, L2,  R3, R4, L3, L4,  delay_ms }
// Diagonal A = Front-Right + Back-Left  (R1[0]+R4[5], L2[3]+L3[6])
// Diagonal B = Front-Left  + Back-Right (L1[2]+L4[7], R2[1]+R3[4])
//
// Tuning guide (use web UI sliders to verify your robot's actual directions):
//   BODY_FWD=70, BODY_BCK=110  — if these are backwards, swap them
//   FOOT_UP=120, FOOT_DN=90    — if legs don't lift, change FOOT_UP to 60
//
// Run with serial command: "walk"
// Stop with: "stop" or "home"

#define BODY_FWD 70
#define BODY_BCK 110
#define FOOT_UP 120
#define FOOT_DN 90

const int walk_trot[][9] = {
    // Diag-A (FR+BL) lifts and steps forward, Diag-B (FL+BR) on ground
    //            R1         R2         L1         L2         R3       R4       L3       L4
    {BODY_FWD, BODY_BCK, BODY_BCK, BODY_FWD, FOOT_DN, FOOT_UP, FOOT_UP, FOOT_DN, 220},
    // Diag-A lands (brief weight transfer)
    {BODY_FWD, BODY_BCK, BODY_BCK, BODY_FWD, FOOT_DN, FOOT_DN, FOOT_DN, FOOT_DN, 80},
    // Diag-B (FL+BR) lifts and steps forward, Diag-A (FR+BL) on ground
    {BODY_BCK, BODY_FWD, BODY_FWD, BODY_BCK, FOOT_UP, FOOT_DN, FOOT_DN, FOOT_UP, 220},
    // Diag-B lands
    {BODY_BCK, BODY_FWD, BODY_FWD, BODY_BCK, FOOT_DN, FOOT_DN, FOOT_DN, FOOT_DN, 80},
};

// ─── HELPER: play a raw C array ─────────────────────────────────────────────────────────
template <int N>
void runAnimation(const int (&anim)[N][9])
{
    for (int i = 0; i < N; i++)
    {
        int angles[8];
        for (int j = 0; j < 8; j++)
            angles[j] = anim[i][j];
        playFrame(angles, anim[i][8]);
    }
}

// ─── COMMAND DISPATCHER ─────────────────────────────────────────────────────────────────
// Called from main.cpp for any serial command not handled by the built-in list.
// Add your custom commands here!
inline void playHardcodedAnimation(String cmd)
{

    // Example built-in
    if (cmd == "dance")
    {
        Serial.println("Dancing!");
        runAnimation(example_dance);
    }

    else if (cmd == "walk")
    {
        Serial.println("Walking (trot)...");
        for (int rep = 0; rep < 10; rep++)
            runAnimation(walk_trot);
        goHome();
    }

    // ── ADD YOUR COMMANDS BELOW ──────────────────────────────────────────────
    // else if (cmd == "wave") {
    //     Serial.println("Waving!");
    //     runAnimation(my_animation);
    // }
    // ─────────────────────────────────────────────────────────────────────────

    else
    {
        Serial.print("Unknown command: ");
        Serial.println(cmd);
        Serial.println("Type 'help' for all available commands.");
    }
}
