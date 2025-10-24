/*
  RecyFi Complete System - ESP32 Dev Kit 1
  Integrates AS7265x Plastic Detection with Servo, Ultrasonic Sensors, TFT Display, and Buzzer
  
  Hardware Configuration:
  - AS7265x Spectral Sensor: I2C (SDA=D21, SCL=D22)
  - Servo: D13
  - Ultrasonic 1 (Below Bin): Trig=D27, Echo=D14
  - Ultrasonic 2: Trig=D25, Echo=D26
  - TFT Display: CS=D5, RESET=D4, DC=D2, SDI=D23, SCK=D18
  - Buzzer: D33, D32
*/

#include "SparkFun_AS7265X.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <Servo.h>
#include <TFT_eSPI.h>
#include <TFT_eFEX.h>

// AS7265x Sensor
AS7265X sensor;

// Servo
Servo binServo;
const int SERVO_PIN = 13;

// Ultrasonic Sensors
const int ULTRA1_TRIG = 27;
const int ULTRA1_ECHO = 14;
const int ULTRA2_TRIG = 25;
const int ULTRA2_ECHO = 26;

// Buzzer
const int BUZZER1 = 33;
const int BUZZER2 = 32;

// TFT Display
TFT_eSPI tft = TFT_eSPI();
TFT_eFEX fex = TFT_eFEX(&tft);

// WiFi
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverUrl = "http://your-recyfi-server.com/api/plastic-detect";

// System State
bool plasticDetected = false;
unsigned long detectionTime = 0;
unsigned long lastDisplayUpdate = 0;
int currentPlasticType = -1; // -1: none, 0-4: PA, PE, PP, PS, PVC

// Model Structure
struct PlasticSignature {
  float env_mean, env_std;
  float ldir_mean, ldir_std;
  float ftir_mean, ftir_std;
};

PlasticSignature signatures[5];
const char* plasticNames[] = {"PA", "PE", "PP", "PS", "PVC"};

void setup() {
  Serial.begin(115200);
  Serial.println("=== RecyFi Complete System ===");
  
  // Initialize all components
  initializeDisplay();
  initializeServo();
  initializeUltrasonic();
  initializeBuzzer();
  initializeSensor();
  initializeModel();
  connectWiFi();
  
  // Startup sequence
  startupSequence();
  
  Serial.println("System Ready!");
  displayWelcome();
}

void loop() {
  // Check for plastic insertion
  if (checkForPlastic()) {
    performPlasticDetection();
  }
  
  // Update display periodically
  if (millis() - lastDisplayUpdate > 1000) {
    updateDisplay();
    lastDisplayUpdate = millis();
  }
  
  // Reset servo after 3 seconds
  if (plasticDetected && (millis() - detectionTime > 3000)) {
    resetServo();
  }
  
  delay(100);
}

void initializeDisplay() {
  tft.init();
  tft.setRotation(3); // Landscape
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  
  Serial.println("TFT Display initialized");
}

void initializeServo() {
  binServo.attach(SERVO_PIN);
  binServo.write(90); // Center position
  Serial.println("Servo initialized");
}

void initializeUltrasonic() {
  pinMode(ULTRA1_TRIG, OUTPUT);
  pinMode(ULTRA1_ECHO, INPUT);
  pinMode(ULTRA2_TRIG, OUTPUT);
  pinMode(ULTRA2_ECHO, INPUT);
  
  digitalWrite(ULTRA1_TRIG, LOW);
  digitalWrite(ULTRA2_TRIG, LOW);
  
  Serial.println("Ultrasonic sensors initialized");
}

void initializeBuzzer() {
  pinMode(BUZZER1, OUTPUT);
  pinMode(BUZZER2, OUTPUT);
  digitalWrite(BUZZER1, LOW);
  digitalWrite(BUZZER2, LOW);
  
  Serial.println("Buzzer initialized");
}

void initializeSensor() {
  if (sensor.begin() == false) {
    Serial.println("ERROR: AS7265x sensor not connected!");
    displayError("SENSOR ERROR");
    digitalWrite(BUZZER1, HIGH);
    while (1) delay(100);
  }
  
  Serial.println("AS7265x sensor initialized");
}

void initializeModel() {
  // PA (Polyamide)
  signatures[0] = {0.0748, 0.0672, 0.2068, 0.2839, 0.0336, 0.0123};
  
  // PE (Polyethylene)
  signatures[1] = {0.0748, 0.0672, 0.1619, 0.3233, 0.0053, 0.0032};
  
  // PP (Polypropylene)
  signatures[2] = {0.0748, 0.0672, 0.0947, 0.1640, 0.0254, 0.0146};
  
  // PS (Polystyrene)
  signatures[3] = {0.0748, 0.0672, 0.1884, 0.2235, 0.0208, 0.0089};
  
  // PVC (Polyvinylchloride)
  signatures[4] = {0.0748, 0.0672, 0.1610, 0.1862, 0.0565, 0.0189};
  
  Serial.println("Model signatures loaded");
}

void startupSequence() {
  // Display startup animation
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("RecyFi", 60, 50);
  
  tft.setTextSize(2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Starting...", 70, 100);
  
  // Test buzzer
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER1, HIGH);
    digitalWrite(BUZZER2, HIGH);
    delay(200);
    digitalWrite(BUZZER1, LOW);
    digitalWrite(BUZZER2, LOW);
    delay(200);
  }
  
  // Test servo
  binServo.write(0);
  delay(500);
  binServo.write(180);
  delay(500);
  binServo.write(90);
  
  delay(1000);
}

bool checkForPlastic() {
  // Read ultrasonic sensors
  long distance1 = readUltrasonic(ULTRA1_TRIG, ULTRA1_ECHO);
  long distance2 = readUltrasonic(ULTRA2_TRIG, ULTRA2_ECHO);
  
  // Check if object detected (distance < 20cm)
  bool objectDetected = (distance1 < 20 || distance2 < 20);
  
  Serial.print("Distances: ");
  Serial.print(distance1);
  Serial.print("cm, ");
  Serial.print(distance2);
  Serial.print("cm - Object: ");
  Serial.println(objectDetected ? "YES" : "NO");
  
  return objectDetected && !plasticDetected;
}

void performPlasticDetection() {
  Serial.println("=== PLASTIC DETECTED! ===");
  plasticDetected = true;
  detectionTime = millis();
  
  // Display detection message
  displayPlasticDetected();
  
  // Sound buzzer
  soundDetectionBuzzer();
  
  // Take spectral measurements
  sensor.takeMeasurements();
  
  // Get all 18 channels
  float channels[18];
  channels[0] = sensor.getCalibratedA(); // 410nm
  channels[1] = sensor.getCalibratedB(); // 435nm
  channels[2] = sensor.getCalibratedC(); // 460nm
  channels[3] = sensor.getCalibratedD(); // 485nm
  channels[4] = sensor.getCalibratedE(); // 510nm
  channels[5] = sensor.getCalibratedF(); // 535nm
  channels[6] = sensor.getCalibratedG(); // 560nm
  channels[7] = sensor.getCalibratedH(); // 585nm
  channels[8] = sensor.getCalibratedR(); // 610nm
  channels[9] = sensor.getCalibratedI(); // 645nm
  channels[10] = sensor.getCalibratedS(); // 680nm
  channels[11] = sensor.getCalibratedJ(); // 705nm
  channels[12] = sensor.getCalibratedT(); // 730nm
  channels[13] = sensor.getCalibratedU(); // 760nm
  channels[14] = sensor.getCalibratedV(); // 810nm
  channels[15] = sensor.getCalibratedW(); // 860nm
  channels[16] = sensor.getCalibratedK(); // 900nm
  channels[17] = sensor.getCalibratedL(); // 940nm
  
  // Classify plastic
  int plasticType = classifyPlastic(channels);
  currentPlasticType = plasticType;
  
  // Display result
  displayPlasticResult(plasticType);
  
  // Move servo
  moveServoToAccept();
  
  // Send to server
  sendDetectionResult(plasticType, channels);
}

int classifyPlastic(float channels[18]) {
  // Calculate features
  float env = calculateEnvIndex(channels);
  float ldir = calculateLDIRIndex(channels);
  float ftir = calculateFTIRIndex(channels);
  
  // Find best match
  int best = -1;
  float bestDist = 999999;
  
  for (int i = 0; i < 5; i++) {
    float dist = calculateDistance(env, ldir, ftir, signatures[i]);
    if (dist < bestDist) {
      bestDist = dist;
      best = i;
    }
  }
  
  float confidence = 1.0 / (1.0 + bestDist);
  
  Serial.print("Classification: ");
  Serial.print(plasticNames[best]);
  Serial.print(" (confidence: ");
  Serial.print(confidence, 3);
  Serial.println(")");
  
  return best;
}

float calculateEnvIndex(float channels[18]) {
  float sum = 0;
  for (int i = 0; i < 4; i++) {
    sum += channels[i];
  }
  return sum / 4.0;
}

float calculateLDIRIndex(float channels[18]) {
  float sum = 0;
  for (int i = 4; i < 8; i++) {
    sum += channels[i];
  }
  return sum / 4.0;
}

float calculateFTIRIndex(float channels[18]) {
  float sum = 0;
  for (int i = 8; i < 12; i++) {
    sum += channels[i];
  }
  return sum / 4.0;
}

float calculateDistance(float env, float ldir, float ftir, PlasticSignature sig) {
  float dist = 0;
  
  if (sig.env_std > 0) dist += pow((env - sig.env_mean) / sig.env_std, 2);
  if (sig.ldir_std > 0) dist += pow((ldir - sig.ldir_mean) / sig.ldir_std, 2);
  if (sig.ftir_std > 0) dist += pow((ftir - sig.ftir_mean) / sig.ftir_std, 2);
  
  return sqrt(dist);
}

void moveServoToAccept() {
  Serial.println("Moving servo to accept position");
  binServo.write(0); // Move left
  delay(1000);
}

void resetServo() {
  Serial.println("Resetting servo to original position");
  binServo.write(90); // Back to center
  plasticDetected = false;
  currentPlasticType = -1;
}

long readUltrasonic(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH);
  return duration * 0.034 / 2; // Convert to cm
}

void soundDetectionBuzzer() {
  // Play detection melody
  int melody[] = {262, 330, 392, 523}; // C, E, G, C
  int durations[] = {200, 200, 200, 400};
  
  for (int i = 0; i < 4; i++) {
    tone(BUZZER1, melody[i], durations[i]);
    tone(BUZZER2, melody[i], durations[i]);
    delay(durations[i] + 50);
  }
  
  noTone(BUZZER1);
  noTone(BUZZER2);
}

void displayWelcome() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("RecyFi", 60, 30);
  
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString("Ready for", 70, 80);
  tft.drawString("Plastic", 80, 110);
  
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.drawString("Insert Bottle", 50, 150);
}

void displayPlasticDetected() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextSize(4);
  tft.drawString("PLASTIC", 40, 40);
  tft.drawString("DETECTED!", 30, 90);
  
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString("Analyzing...", 60, 150);
}

void displayPlasticResult(int plasticType) {
  tft.fillScreen(TFT_BLACK);
  
  // Result header
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("Detected:", 40, 20);
  
  // Plastic type
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextSize(4);
  tft.drawString(plasticNames[plasticType], 70, 60);
  
  // WiFi access granted
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString("WiFi Access", 60, 120);
  tft.drawString("Granted!", 80, 150);
  
  // Success indicator
  tft.fillCircle(280, 90, 15, TFT_GREEN);
}

void updateDisplay() {
  if (!plasticDetected) {
    displayWelcome();
  }
}

void displayError(String message) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_RED, TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString("ERROR:", 80, 50);
  tft.drawString(message, 20, 80);
}

void connectWiFi() {
  Serial.print("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi connection failed");
  }
}

void sendDetectionResult(int plasticType, float channels[18]) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected - skipping server update");
    return;
  }
  
  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");
  
  // Create JSON payload
  String json = "{\"plastic_type\":\"" + String(plasticNames[plasticType]) + 
               "\",\"device_id\":\"recyfi_esp32_001\"";
  
  int httpResponseCode = http.POST(json);
  
  if (httpResponseCode > 0) {
    Serial.print("Server response: ");
    Serial.println(httpResponseCode);
  } else {
    Serial.print("Server error: ");
    Serial.println(httpResponseCode);
  }
  
  http.end();
}