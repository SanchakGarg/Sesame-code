#include "robot.h"

// ============================================================
// CHANNEL MAPPING — change the numbers to match your wiring
// ============================================================
int R1 = 6;
int R2 = 3;
int L1 = 0;
int L2 = 4;
int R3 = 1;
int R4 = 2;
int L3 = 5;
int L4 = 7;

int currentAngles[8] = {90, 90, 90, 90, 90, 90, 90, 90};

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(PCA9685_ADDR);
Preferences prefs;

void loadChannelMapping() {
    prefs.begin("sesame_cfg", false);
    R1 = prefs.getInt("R1", 6);
    R2 = prefs.getInt("R2", 3);
    L1 = prefs.getInt("L1", 0);
    L2 = prefs.getInt("L2", 4);
    R3 = prefs.getInt("R3", 1);
    R4 = prefs.getInt("R4", 2);
    L3 = prefs.getInt("L3", 5);
    L4 = prefs.getInt("L4", 7);
    prefs.end();
}

void saveChannelMapping() {
    prefs.begin("sesame_cfg", false);
    prefs.putInt("R1", R1);
    prefs.putInt("R2", R2);
    prefs.putInt("L1", L1);
    prefs.putInt("L2", L2);
    prefs.putInt("R3", R3);
    prefs.putInt("R4", R4);
    prefs.putInt("L3", L3);
    prefs.putInt("L4", L4);
    prefs.end();
}

void remapJointChannel(String jointName, int newCh) {
    if (newCh < 0 || newCh > 15) {
        Serial.println("Error: Channel must be 0-15");
        return;
    }
    jointName.trim();
    jointName.toUpperCase();
    
    int* targetJoint = nullptr;
    if (jointName == "R1") targetJoint = &R1;
    else if (jointName == "R2") targetJoint = &R2;
    else if (jointName == "L1") targetJoint = &L1;
    else if (jointName == "L2") targetJoint = &L2;
    else if (jointName == "R3") targetJoint = &R3;
    else if (jointName == "R4") targetJoint = &R4;
    else if (jointName == "L3") targetJoint = &L3;
    else if (jointName == "L4") targetJoint = &L4;
    else {
        Serial.print("Error: Unknown joint name ");
        Serial.println(jointName);
        return;
    }

    int oldCh = *targetJoint;
    if (oldCh == newCh) {
        Serial.print(jointName);
        Serial.print(" is already on channel ");
        Serial.println(newCh);
        return;
    }

    int* allJoints[] = {&R1, &R2, &L1, &L2, &R3, &R4, &L3, &L4};
    String allNames[] = {"R1", "R2", "L1", "L2", "R3", "R4", "L3", "L4"};
    for (int i = 0; i < 8; i++) {
        if (*allJoints[i] == newCh) {
            *allJoints[i] = oldCh;
            Serial.print("Swapped ");
            Serial.print(allNames[i]);
            Serial.print(" to channel ");
            Serial.println(oldCh);
            break;
        }
    }

    *targetJoint = newCh;
    Serial.print("Set ");
    Serial.print(jointName);
    Serial.print(" to channel ");
    Serial.println(newCh);
    
    saveChannelMapping();
    Serial.println("Mapping saved to memory.");
}

// ============================================================
// HELPER: SET ONE SERVO TO AN ANGLE (0–180)
// ============================================================
void setServo(int channel, int angle)
{
    // Hardware inversion for servos mounted opposite to their pairs
    if (channel == R2 || channel == L1 || channel == R4 || channel == L3)
    {
        angle = 180 - angle;
    }

    angle = constrain(angle, 0, 180);
    int pulse = map(angle, 0, 180, SERVO_MIN, SERVO_MAX);
    pwm.setPWM(channel, 0, pulse);
}

// ============================================================
// HELPER: PLAY ONE FRAME
// angles[] order: { R1, R2, L1, L2, R3, R4, L3, L4 }
// ============================================================
void playFrame(int angles[8], int delayMs)
{
    for (int i = 0; i < 8; i++)
    {
        currentAngles[i] = angles[i];
    }

    setServo(R1, angles[0]);
    setServo(R2, angles[1]);
    setServo(L1, angles[2]);
    setServo(L2, angles[3]);
    setServo(R3, angles[4]);
    setServo(R4, angles[5]);
    setServo(L3, angles[6]);
    setServo(L4, angles[7]);
    delay(delayMs);
}

// ============================================================
// HELPER: SET ONE JOINT BY INDEX (0-7) FOR WEB UI
// ============================================================
void setJointAngle(int index, int angle)
{
    if (index < 0 || index > 7)
        return;
    currentAngles[index] = constrain(angle, 0, 180);

    switch (index)
    {
    case 0:
        setServo(R1, currentAngles[0]);
        break;
    case 1:
        setServo(R2, currentAngles[1]);
        break;
    case 2:
        setServo(L1, currentAngles[2]);
        break;
    case 3:
        setServo(L2, currentAngles[3]);
        break;
    case 4:
        setServo(R3, currentAngles[4]);
        break;
    case 5:
        setServo(R4, currentAngles[5]);
        break;
    case 6:
        setServo(L3, currentAngles[6]);
        break;
    case 7:
        setServo(L4, currentAngles[7]);
        break;
    }
}

// ============================================================
// HELPER: ALL SERVOS TO HOME (flat X = all 90 degrees)
// ============================================================
void goHome()
{
    int home[8] = {90, 90, 90, 90, 90, 90, 90, 90};
    playFrame(home, 500);
}

// ============================================================
// HELPER: DISENGAGE ALL SERVOS (cut PWM signal — motors go limp)
// ============================================================
void disengageServos()
{
    int channels[8] = {R1, R2, L1, L2, R3, R4, L3, L4};
    for (int i = 0; i < 8; i++)
    {
        pwm.setPWM(channels[i], 0, 4096); // 4096 = PCA9685 full-OFF bit, cuts signal completely
    }
    Serial.println("Servos disengaged.");
}

// ============================================================
// HELPER: WIGGLE ONE SERVO ±20° FOR TESTING
// ============================================================
void wiggleServo(int channel)
{
    Serial.print("Wiggling channel ");
    Serial.println(channel);
    setServo(channel, 110);
    delay(400);
    setServo(channel, 70);
    delay(400);
    setServo(channel, 90);
    delay(300);
    Serial.println("Done.");
}