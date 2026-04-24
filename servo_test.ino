#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Preferences.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();
Preferences prefs;

#define SERVO_FREQ 50
#define NUM_SERVOS 5

// Servo names for clarity
const char* servoNames[NUM_SERVOS] = {
  "Base", "Shoulder", "Elbow", "Waist", "Gripper"
};

// ✅ Per-servo MIN/MAX — calibrate each one individually
// Index:         Base  Shoulder  Elbow  Waist  Gripper(SG90)
int servoMin[NUM_SERVOS] = { 100,   100,    100,   100,   150 };
int servoMax[NUM_SERVOS] = { 525,   525,    525,   525,   600 };

// 👉 Set initial angles (VERY IMPORTANT for your arm geo4metry)
int defaultAngle[NUM_SERVOS] = {
  75,   // Base
  100,   // Shoulder
  70,   // Elbow
  80,   // Waist
  90    // Gripper (slightly cl4 904 120
};

int currentAngle[NUM_SERVOS];

// ✅ Convert angle → PWM pulse using per-servo min/max
int angleToPulse(uint8_t servo, int angle) {
  return map(angle, 0, 180, servoMin[servo], servoMax[servo]);
}

// Smooth movement
void moveServoSmooth(uint8_t servo, int targetAngle) {
  int step = (targetAngle > currentAngle[servo]) ? 1 : -1;

  for (int angle = currentAngle[servo]; angle != targetAngle; angle += step) {
    pwm.setPWM(servo, 0, angleToPulse(servo, angle));
    delay(50);
  }

  pwm.setPWM(servo, 0, angleToPulse(servo, targetAngle));
  currentAngle[servo] = targetAngle;

  // Save position
  String key = "s" + String(servo);
  prefs.putInt(key.c_str(), targetAngle);
}

void setup() {
  Serial.begin(9600);

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQ);

  prefs.begin("servoPos", false);

  Serial.println("Loading saved positions...");

  // Load saved positions or defaults
  for (int i = 0; i < NUM_SERVOS; i++) {
    String key = "s" + String(i);

    if (prefs.isKey(key.c_str())) {
      currentAngle[i] = prefs.getInt(key.c_str());
    } else {
      currentAngle[i] = defaultAngle[i];
    }

    pwm.setPWM(i, 0, angleToPulse(i, currentAngle[i]));
    delay(100);
  }

  Serial.println("\nReady!");
  Serial.println("Control format:");
  Serial.println("servo angle  → Example: 0 120");
  Serial.println("0=Base, 1=Shoulder, 2=Elbow, 3=Waist, 4=Gripper\n");

  // ✅ Print loaded config for easy verification
  Serial.println("Servo Config:");
  for (int i = 0; i < NUM_SERVOS; i++) {
    Serial.print("  ");
    Serial.print(servoNames[i]);
    Serial.print(" → Min: ");
    Serial.print(servoMin[i]);
    Serial.print(" | Max: ");
    Serial.print(servoMax[i]);
    Serial.print(" | Angle: ");
    Serial.println(currentAngle[i]);
  }
  Serial.println();
}

void loop() {
  if (Serial.available()) {
    int servo = Serial.parseInt();
    int angle = Serial.parseInt();

    if (servo >= 0 && servo < NUM_SERVOS && angle >= 0 && angle <= 180) {
      Serial.print(servoNames[servo]);
      Serial.print(" → ");
      Serial.println(angle);

      moveServoSmooth(servo, angle);
    } else {
      Serial.println("Invalid! Use: servo(0-4) angle(0-180)");
    }

    while (Serial.available()) Serial.read();
  }
}