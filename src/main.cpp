#include "core/robot.h"
#include "core/webui.h"
#include "core/storage.h"
#include "custom_animations.h"

// ============================================================
// GLOBAL STATE
// ============================================================
String currentStatus  = "Idle";
String lastCommand    = "";
bool   isBusy         = false;
String pendingCommand = "";

// Pending slider servo update (set by async handler, applied in loop)
volatile int pendingServoIdx = -1;
volatile int pendingServoAng = 90;

// Pending frame playback (set by async handler, applied in loop)
String pendingPlayFrames = "";
bool   pendingIsLoop     = false;

// Loop state
bool   isLooping      = false;
String loopFramesJson = "";

// ============================================================
// COMMAND EXECUTOR
// ============================================================
// ── Helper: print all serial commands ─────────────────────────
void printSerialHelp() {
    Serial.println("=================================");
    Serial.println(" SERIAL COMMANDS:");
    Serial.println("=================================");
    Serial.println(" Direct Control (Joints):");
    Serial.println("   <joint> to <angle>       e.g.  r4 to 90");
    Serial.println("   <joint> <joint> ...       e.g.  l4 r4  (wiggle listed joints)");
    Serial.println(" Direct Control (RAW PCA9685 channel, no joint mapping):");
    Serial.println("   ch <ch> to <angle>        e.g.  ch 2 to 90");
    Serial.println("   <ch> <angle>              e.g.  2 90  (multi-supported: 2 90 5 45)");
    Serial.println("");
    Serial.println(" Channel Remapping:");
    Serial.println("   <joint> ch <ch>           e.g.  r4 ch 5  (swaps and saves to EEPROM)");
    Serial.println("");
    Serial.println(" Built-in commands:");
    Serial.println("   home       → all servos to home pose (90°)");
    Serial.println("   x          → flat X (all 90°)");
    Serial.println("   stop       → stop any running animation/loop");
    Serial.println("   disengage  → cut PWM, servos go limp");
    Serial.println("   angles     → print current servo angles");
    Serial.println("   help       → show this help message");
    Serial.println("");
    Serial.println(" Wiggle test (±20° on one or more joints):");
    Serial.println("   r1         → wiggle r1 only");
    Serial.println("   l4 r4      → wiggle l4, then r4");
    Serial.println("   r1 r2 l1   → wiggle r1, r2, l1 in sequence");
    Serial.println("");
    Serial.println(" Custom animations:");
    Serial.println("   dance, walk  (+ anything you add in custom_animations.h)");
    Serial.println("=================================");
}

// ── Helper: return PCA9685 channel for a joint name, -1 if unknown ─
int getJointChannelByName(const String& name) {
    if (name == "r1") return R1;
    if (name == "r2") return R2;
    if (name == "l1") return L1;
    if (name == "l2") return L2;
    if (name == "r3") return R3;
    if (name == "r4") return R4;
    if (name == "l3") return L3;
    if (name == "l4") return L4;
    return -1;
}

// ── Helper: wiggle one or more space-separated joint names ──────
// Returns true if every token was a valid joint name and wiggles were run.
// Returns false if any token is not a joint name (caller should try other parsers).
bool tryMultiJointWiggle(const String& cmd) {
    int channels[8];
    int count = 0;

    int start = 0;
    while (start <= (int)cmd.length() && count <= 8) {
        int sp = cmd.indexOf(' ', start);
        String token = (sp == -1) ? cmd.substring(start) : cmd.substring(start, sp);
        token.trim();
        start = (sp == -1) ? cmd.length() + 1 : sp + 1;

        if (token.length() == 0) continue;

        int ch = getJointChannelByName(token);
        if (ch == -1) return false; // not a joint — not our command
        channels[count++] = ch;
    }

    if (count == 0) return false;

    for (int i = 0; i < count; i++) {
        wiggleServo(channels[i]);
    }
    return true;
}

// ── Helper: try parsing "<ch> <angle>" pairs from serial input ─
// Returns true if the input was numeric servo control, false otherwise.
// Drives PCA9685 channels DIRECTLY — no joint mapping, no inversion.
// Completely independent from robot.cpp.
bool tryParseServoControl(const String& cmd) {
    // Quick check: first character must be a digit
    if (cmd.length() == 0 || !isDigit(cmd.charAt(0))) return false;

    const char* p = cmd.c_str();
    int pairsApplied = 0;

    while (*p) {
        // Skip whitespace
        while (*p == ' ') p++;
        if (!*p) break;

        // Parse channel number
        if (!isDigit((unsigned char)*p)) {
            if (pairsApplied == 0) return false;   // not a servo command at all
            break;
        }
        int ch = 0;
        while (isDigit((unsigned char)*p)) { ch = ch * 10 + (*p - '0'); p++; }

        // Skip whitespace between channel and angle
        while (*p == ' ') p++;
        if (!*p) {
            if (pairsApplied == 0) return false;
            Serial.println("Warning: missing angle for channel");
            break;
        }

        // Parse angle number
        if (!isDigit((unsigned char)*p)) {
            if (pairsApplied == 0) return false;
            break;
        }
        int ang = 0;
        while (isDigit((unsigned char)*p)) { ang = ang * 10 + (*p - '0'); p++; }

        // Validate channel (PCA9685 has 16 channels: 0-15)
        if (ch < 0 || ch > 15) {
            Serial.print("Error: channel "); Serial.print(ch);
            Serial.println(" out of range (0-15)");
            continue;
        }
        ang = constrain(ang, 0, 180);

        // Drive PCA9685 directly — NO joint mapping, NO inversion
        int pulse = map(ang, 0, 180, SERVO_MIN, SERVO_MAX);
        pwm.setPWM(ch, 0, pulse);

        Serial.print("PCA9685 ch"); Serial.print(ch);
        Serial.print(" -> "); Serial.print(ang);
        Serial.println(" deg");
        pairsApplied++;
    }

    return pairsApplied > 0;
}

void executeCommand(String cmd)
{
    if (cmd == "stop") {
        isLooping     = false;
        loopFramesJson = "";
        currentStatus = "Stopped";
        return;
    }

    if (cmd == "disengage") {
        isLooping     = false;
        loopFramesJson = "";
        disengageServos();
        currentStatus = "Disengaged";
        return;
    }

    if (cmd == "help") {
        printSerialHelp();
        return;
    }

    if (cmd == "angles") {
        Serial.print("Current angles: [");
        const char* names[] = {"R1","R2","L1","L2","R3","R4","L3","L4"};
        for (int i = 0; i < 8; i++) {
            Serial.print(names[i]);
            Serial.print("=");
            Serial.print(currentAngles[i]);
            if (i < 7) Serial.print(", ");
        }
        Serial.println("]");
        return;
    }

    // Parse "r4 ch 5" -> remap
    if (cmd.length() > 5 && cmd.indexOf(" ch ") > 0) {
        int chIdx = cmd.indexOf(" ch ");
        String j = cmd.substring(0, chIdx);
        String c = cmd.substring(chIdx + 4);
        int newCh = c.toInt();
        if (j == "r1" || j == "r2" || j == "l1" || j == "l2" || j == "r3" || j == "r4" || j == "l3" || j == "l4") {
            remapJointChannel(j, newCh);
            lastCommand = cmd;
            currentStatus = "Idle";
            return;
        }
    }

    // Parse "ch 0 to 90" -> move PCA channel to angle
    if (cmd.startsWith("ch ") && cmd.indexOf(" to ") > 0) {
        int toIdx = cmd.indexOf(" to ");
        String c = cmd.substring(3, toIdx);
        String a = cmd.substring(toIdx + 4);
        int ch = c.toInt();
        int angle = a.toInt();
        if (ch >= 0 && ch <= 15) {
            angle = constrain(angle, 0, 180);
            int pulse = map(angle, 0, 180, SERVO_MIN, SERVO_MAX);
            pwm.setPWM(ch, 0, pulse);
            Serial.print("PCA9685 ch"); Serial.print(ch); Serial.print(" -> "); Serial.print(angle); Serial.println(" deg");
            lastCommand = cmd;
            currentStatus = "Idle";
            return;
        }
    }

    // Parse "r4 to 90" -> move joint to angle
    if (cmd.indexOf(" to ") > 0 && !cmd.startsWith("ch ")) {
        int toIdx = cmd.indexOf(" to ");
        String j = cmd.substring(0, toIdx);
        String a = cmd.substring(toIdx + 4);
        int angle = a.toInt();
        int jIdx = -1;
        if (j == "r1") jIdx = 0;
        else if (j == "r2") jIdx = 1;
        else if (j == "l1") jIdx = 2;
        else if (j == "l2") jIdx = 3;
        else if (j == "r3") jIdx = 4;
        else if (j == "r4") jIdx = 5;
        else if (j == "l3") jIdx = 6;
        else if (j == "l4") jIdx = 7;
        
        if (jIdx != -1) {
            setJointAngle(jIdx, angle);
            Serial.print(j); Serial.print(" -> "); Serial.print(angle); Serial.println(" deg");
            lastCommand = cmd;
            currentStatus = "Idle";
            return;
        }
    }

    // Try numeric servo control: "0 90" or "0 90 3 45"
    if (tryParseServoControl(cmd)) {
        lastCommand   = cmd;
        currentStatus = "Idle";
        return;
    }

    // Multi-joint wiggle: "r4", "l4 r4", "r1 r2 l1", etc.
    if (tryMultiJointWiggle(cmd)) {
        lastCommand   = cmd;
        currentStatus = "Idle";
        return;
    }

    isBusy = true;

    if (cmd == "home") {
        currentStatus = "Going Home";
        goHome();
    }
    else if (cmd == "x") {
        currentStatus = "Flat X";
        for (int i = 0; i < 8; i++) setJointAngle(i, 90);
    }
    else {
        playHardcodedAnimation(cmd);
        isBusy = false;
        return;
    }

    lastCommand   = cmd;
    currentStatus = "Idle";
    isBusy        = false;
}

// ============================================================
// SETUP
// ============================================================
void setup()
{
    Serial.begin(115200);
    delay(1000);
    
    // Load channel mappings from EEPROM/Preferences
    loadChannelMapping();

    pwm.begin();
    pwm.setOscillatorFrequency(27000000);
    pwm.setPWMFreq(SERVO_FREQ);
    delay(100);

    goHome();
    setupWebServer();

    Serial.println("=================================");
    Serial.println(" Sesame Spider Ready!");
    Serial.println("=================================");
    Serial.print(" WiFi IP: ");
    if (WiFi.getMode() == WIFI_MODE_AP)
        Serial.println(WiFi.softAPIP());
    else
        Serial.println(WiFi.localIP());
    Serial.println("=================================");
    Serial.println(" Type 'help' for all serial commands");
    Serial.println("=================================");
}

// ============================================================
// LOOP
// ============================================================
void loop()
{
    // Serial commands
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim(); cmd.toLowerCase();
        executeCommand(cmd);
    }

    // Apply queued slider servo update (non-blocking)
    if (pendingServoIdx >= 0 && !isBusy) {
        int idx = pendingServoIdx;
        int ang = pendingServoAng;
        pendingServoIdx = -1;
        setJointAngle(idx, ang);
    }

    // Handle pending web command
    if (pendingCommand.length() > 0) {
        String cmd = pendingCommand;
        pendingCommand = "";
        Serial.print("[Web] "); Serial.println(cmd);
        executeCommand(cmd);
    }

    // Handle incoming frame playback request
    if (pendingPlayFrames.length() > 0 && !isBusy) {
        String frames = pendingPlayFrames;
        bool   doLoop = pendingIsLoop;
        pendingPlayFrames = "";

        if (doLoop) {
            isLooping      = true;
            loopFramesJson = frames;
        }

        isBusy = true;
        currentStatus = doLoop ? "Looping" : "Playing";
        playFramesFromJson(frames);
        currentStatus = "Idle";
        isBusy = false;
    }

    // Continue looping
    if (isLooping && !isBusy) {
        if (pendingCommand == "stop") {
            isLooping      = false;
            loopFramesJson = "";
            pendingCommand = "";
            currentStatus  = "Stopped";
        } else {
            isBusy = true;
            currentStatus = "Looping";
            playFramesFromJson(loopFramesJson);
            isBusy = false;
            // isLooping stays true — keeps going
        }
    }
}