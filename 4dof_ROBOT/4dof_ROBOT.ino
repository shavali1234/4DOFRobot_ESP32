#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define NUM_SERVOS 5
#define SERVO_FREQ 50
#define IR_PIN 4

// WiFi
const char* ssid = "..";
const char* password = "MULLA662";

// OLED
Adafruit_SH1106G display(128, 64, &Wire, -1);

// Servo driver
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();
Preferences prefs;
WebServer server(80);

// Servo limits
int servoMinAngle[NUM_SERVOS] = {0,50,0,0,90};
int servoMaxAngle[NUM_SERVOS] = {180,150,180,180,130};

// PWM calibration
int servoMin[NUM_SERVOS] = {100,100,100,100,150};
int servoMax[NUM_SERVOS] = {525,525,525,525,600};

// Default (HOME) angles
int defaultAngle[NUM_SERVOS] = {75,100,70,75,130};
int currentAngle[NUM_SERVOS];

const char* names[NUM_SERVOS] = {"B","S","E","W","G"};

// Modes
bool autoMode = false;
String robotStatus = "Idle";

// Positions
int pickPos[NUM_SERVOS]  = {70,120,60,75,110};
int placePos[NUM_SERVOS] = {120,90,80,75,90};

// Convert
int angleToPulse(uint8_t s, int a) {
  return map(a, 0, 180, servoMin[s], servoMax[s]);
}

// OLED
void updateOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(0, 0);
  display.print(autoMode ? "AUTO" : "MAN");

  display.setCursor(40, 0);
  display.print(robotStatus);

  display.setCursor(0, 10);
  display.print(WiFi.localIP());

  for (int i = 0; i < NUM_SERVOS; i++) {
    int x = (i % 2 == 0) ? 0 : 64;
    int y = 22 + (i / 2) * 10;

    display.setCursor(x, y);
    display.print(names[i]);
    display.print(":");
    display.print(currentAngle[i]);
  }

  display.display();
}

// Smooth move
void moveServoSmooth(uint8_t s, int target) {
  target = constrain(target, servoMinAngle[s], servoMaxAngle[s]);

  int step = (target > currentAngle[s]) ? 1 : -1;

  for (int a = currentAngle[s]; a != target; a += step) {
    pwm.setPWM(s, 0, angleToPulse(s, a));
    delay(8);
  }

  pwm.setPWM(s, 0, angleToPulse(s, target));
  currentAngle[s] = target;

  prefs.putInt(("s"+String(s)).c_str(), target);
  updateOLED();
}

// Move all (step-by-step)
void moveAll(int pos[]) {
  for (int i = 0; i < NUM_SERVOS; i++) {
    moveServoSmooth(i, pos[i]);
    delay(150);
  }
}

// HOME FUNCTION
void moveToHome() {
  robotStatus = "Home";
  updateOLED();

  for (int i = 0; i < NUM_SERVOS; i++) {
    moveServoSmooth(i, defaultAngle[i]);
    delay(150);
  }

  robotStatus = "Ready";
  updateOLED();
}

// AUTO sequence
void autoPickPlace() {

  robotStatus = "Pick";
  updateOLED();
  moveAll(pickPos);

  robotStatus = "Grip";
  updateOLED();
  moveServoSmooth(4, 90);   // CLOSE

  robotStatus = "Place";
  updateOLED();
  moveAll(placePos);

  robotStatus = "Rel";
  updateOLED();
  moveServoSmooth(4, 130);  // OPEN

  robotStatus = "Done";
  updateOLED();
}

// File serve
void handleFile(String path) {
  if (path.endsWith("/")) path += "index.html";

  String type = "text/plain";
  if (path.endsWith(".html")) type="text/html";
  else if (path.endsWith(".css")) type="text/css";
  else if (path.endsWith(".js")) type="application/javascript";

  File file = LittleFS.open(path,"r");
  if (!file) {
    server.send(404,"text/plain","Not Found");
    return;
  }

  server.streamFile(file,type);
  file.close();
}

// APIs
void handleSet() {
  if (autoMode) return;

  int s = server.arg("servo").toInt();
  int a = server.arg("angle").toInt();

  if (s>=0 && s<NUM_SERVOS) moveServoSmooth(s,a);

  server.send(200,"text/plain","OK");
}

void handleMode() {
  String m = server.arg("mode");

  if (m=="auto") {
    autoMode = true;
    robotStatus = "Wait";
  } else {
    autoMode = false;
    robotStatus = "Manual";
  }

  updateOLED();
  server.send(200,"text/plain","OK");
}

// HOME API
void handleHome() {
  if (!autoMode) {
    moveToHome();
  }
  server.send(200,"text/plain","OK");
}

// STATUS API
void handleStatus() {
  String json = "{";

  json += "\"mode\":\"" + String(autoMode?"AUTO":"MANUAL") + "\",";
  json += "\"status\":\"" + robotStatus + "\",";

  json += "\"angles\":[";
  for (int i = 0; i < NUM_SERVOS; i++) {
    json += String(currentAngle[i]);
    if (i < NUM_SERVOS - 1) json += ",";
  }
  json += "]";

  json += "}";

  server.send(200,"application/json",json);
}

void setup() {
  Serial.begin(115200);

  pinMode(IR_PIN, INPUT);

  pwm.begin();
  pwm.setPWMFreq(SERVO_FREQ);

  prefs.begin("servoPos", false);

  display.begin(0x3C, true);

  // Load saved positions
  for (int i=0;i<NUM_SERVOS;i++) {
    String k="s"+String(i);
    currentAngle[i]=prefs.isKey(k.c_str())?prefs.getInt(k.c_str()):defaultAngle[i];
    pwm.setPWM(i,0,angleToPulse(i,currentAngle[i]));
    delay(100);
  }

  LittleFS.begin();

  // WiFi
  WiFi.begin(ssid,password);
  Serial.print("Connecting");

  while (WiFi.status()!=WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  updateOLED();

  // 🔥 Move to HOME after boot
  delay(500);
  moveToHome();

  // Server
  server.on("/", [](){handleFile("/index.html");});
  server.on("/set", handleSet);
  server.on("/mode", handleMode);
  server.on("/home", handleHome);
  server.on("/status", handleStatus);

  server.on("/pick", []() {
  if (!autoMode) moveAll(pickPos);
  server.send(200, "text/plain", "OK");
  });

  server.on("/place", []() {
  if (!autoMode) moveAll(placePos);
  server.send(200, "text/plain", "OK");
  });

  server.onNotFound([](){handleFile(server.uri());});

  server.begin();
}

void loop() {
  server.handleClient();

  if (autoMode && digitalRead(IR_PIN)==LOW) {
    robotStatus = "Detect";
    updateOLED();
    delay(300);

    autoPickPlace();
  }
}