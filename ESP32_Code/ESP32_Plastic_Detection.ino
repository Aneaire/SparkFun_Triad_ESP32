/*
  Plastic Detection with AS7265x Sensor and ESP32
  Integrates trained ML model with real-time sensor readings
  
  Hardware Connections:
  - AS7265x Spectral Triad connected via I2C
  - ESP32 development board
  - Serial output at 115200 baud
  
  Features:
  - Real-time plastic classification
  - Confidence scoring
  - LED feedback for detection
  - WiFi integration for RecyFi system
*/

#include "SparkFun_AS7265X.h"
#include <WiFi.h>
#include <HTTPClient.h>

// AS7265x sensor setup
AS7265X sensor;

// WiFi credentials (update with your network)
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// RecyFi server endpoint
const char* serverUrl = "http://your-recyfi-server.com/api/plastic-detect";

// LED pins for feedback
const int detectionLED = 2;  // Built-in LED on ESP32
const int successLED = 4;     // Green LED for successful detection
const int errorLED = 5;        // Red LED for errors

// Model parameters (from our trained model)
struct PlasticSignature {
  float wavenumber_mean, wavenumber_std;
  float environmental_mean, environmental_std;
  float ldir_mean, ldir_std;
  float ftir_mean, ftir_std;
};

// Trained signatures for each plastic type
PlasticSignature signatures[5];

void setup() {
  Serial.begin(115200);
  Serial.println("=== RecyFi Plastic Detection System ===");
  
  // Initialize LED pins
  pinMode(detectionLED, OUTPUT);
  pinMode(successLED, OUTPUT);
  pinMode(errorLED, OUTPUT);
  
  // Initialize sensor
  if (sensor.begin() == false) {
    Serial.println("ERROR: Sensor not connected. Check wiring.");
    digitalWrite(errorLED, HIGH);
    while (1) delay(100);
  }
  
  Serial.println("AS7265x sensor initialized successfully");
  
  // Initialize trained model signatures
  initializeModel();
  
  // Connect to WiFi
  connectWiFi();
  
  Serial.println("System ready. Starting detection...");
  digitalWrite(successLED, HIGH);
  delay(1000);
  digitalWrite(successLED, LOW);
}

void loop() {
  // Take spectral measurements
  sensor.takeMeasurements();
  
  // Get calibrated values from all 18 channels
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
  
  // Process sensor data for plastic detection
  detectPlastic(channels);
  
  // Wait before next reading
  delay(2000); // 2 seconds between readings
}

void initializeModel() {
  // Load trained signatures from our Python model
  // These values come from simple_plastic_model.json
  
  // PA (Polyamide/Nylon)
  signatures[0] = {
    1387.5, 238.30,                    // wavenumber
    0.0748, 0.0672,                   // environmental
    0.2068, 0.2839,                   // ldir
    0.0336, 0.0123                    // ftir
  };
  
  // PE (Polyethylene)
  signatures[1] = {
    1387.5, 238.30,                    // wavenumber
    0.0748, 0.0672,                   // environmental
    0.1619, 0.3233,                   // ldir
    0.0053, 0.0032                    // ftir
  };
  
  // PP (Polypropylene)
  signatures[2] = {
    1387.5, 238.30,                    // wavenumber
    0.0748, 0.0672,                   // environmental
    0.0947, 0.1640,                   // ldir
    0.0254, 0.0146                    // ftir
  };
  
  // PS (Polystyrene)
  signatures[3] = {
    1387.5, 238.30,                    // wavenumber
    0.0748, 0.0672,                   // environmental
    0.1884, 0.2235,                   // ldir
    0.0208, 0.0089                    // ftir
  };
  
  // PVC (Polyvinylchloride)
  signatures[4] = {
    1387.5, 238.30,                    // wavenumber
    0.0748, 0.0672,                   // environmental
    0.1610, 0.1862,                   // ldir
    0.0565, 0.0189                    // ftir
  };
  
  Serial.println("Model signatures loaded");
}

void detectPlastic(float channels[18]) {
  digitalWrite(detectionLED, HIGH);
  
  // Convert AS7265x channels to model input format
  // We'll use representative values from the visible spectrum
  float wavenumber = 1387.5;  // Average wavenumber from training
  float environmental = calculateEnvironmentalIndex(channels);
  float ldir = calculateLDIRIndex(channels);
  float ftir = calculateFTIRIndex(channels);
  
  // Find best match using Euclidean distance
  int bestMatch = -1;
  float bestDistance = FLT_MAX;
  float confidence = 0.0;
  
  const char* plasticNames[] = {"PA", "PE", "PP", "PS", "PVC"};
  
  for (int i = 0; i < 5; i++) {
    float distance = calculateDistance(
      wavenumber, environmental, ldir, ftir,
      signatures[i]
    );
    
    if (distance < bestDistance) {
      bestDistance = distance;
      bestMatch = i;
    }
  }
  
  // Convert distance to confidence
  confidence = 1.0 / (1.0 + bestDistance);
  
  // Output results
  Serial.print("Detected: ");
  Serial.print(plasticNames[bestMatch]);
  Serial.print(" (Confidence: ");
  Serial.print(confidence, 3);
  Serial.println(")");
  
  // Visual feedback
  if (confidence > 0.3) {
    digitalWrite(successLED, HIGH);
    // Send to server if confidence is good
    sendDetectionResult(plasticNames[bestMatch], confidence, channels);
    delay(1000);
    digitalWrite(successLED, LOW);
  } else {
    digitalWrite(errorLED, HIGH);
    delay(500);
    digitalWrite(errorLED, LOW);
  }
  
  digitalWrite(detectionLED, LOW);
}

float calculateEnvironmentalIndex(float channels[18]) {
  // Calculate environmental index from visible spectrum
  float sum = 0;
  for (int i = 0; i < 6; i++) { // Use first 6 channels (410-535nm)
    sum += channels[i];
  }
  return sum / 6.0;
}

float calculateLDIRIndex(float channels[18]) {
  // Calculate LDIR-like index from green-yellow spectrum
  float sum = 0;
  for (int i = 4; i < 10; i++) { // Channels 510-645nm
    sum += channels[i];
  }
  return sum / 6.0;
}

float calculateFTIRIndex(float channels[18]) {
  // Calculate FTIR-like index from red-near IR spectrum
  float sum = 0;
  for (int i = 8; i < 14; i++) { // Channels 610-760nm
    sum += channels[i];
  }
  return sum / 6.0;
}

float calculateDistance(float wavenumber, float environmental, float ldir, float ftir, 
                   PlasticSignature signature) {
  float distance = 0.0;
  
  // Normalized Euclidean distance
  if (signature.wavenumber_std > 0)
    distance += pow((wavenumber - signature.wavenumber_mean) / signature.wavenumber_std, 2);
  
  if (signature.environmental_std > 0)
    distance += pow((environmental - signature.environmental_mean) / signature.environmental_std, 2);
  
  if (signature.ldir_std > 0)
    distance += pow((ldir - signature.ldir_mean) / signature.ldir_std, 2);
  
  if (signature.ftir_std > 0)
    distance += pow((ftir - signature.ftir_mean) / signature.ftir_std, 2);
  
  return sqrt(distance);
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
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nFailed to connect to WiFi");
    digitalWrite(errorLED, HIGH);
  }
}

void sendDetectionResult(const char* plasticType, float confidence, float channels[18]) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected - skipping server update");
    return;
  }
  
  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");
  
  // Create JSON payload
  String json = "{\"plastic_type\":\"" + String(plasticType) + 
               "\",\"confidence\":" + String(confidence, 3) +
               ",\"sensor_data\":[";
  
  for (int i = 0; i < 18; i++) {
    json += String(channels[i], 6);
    if (i < 17) json += ",";
  }
  json += "]}";
  
  int httpResponseCode = http.POST(json);
  
  if (httpResponseCode > 0) {
    Serial.print("Server response: ");
    Serial.println(httpResponseCode);
  } else {
    Serial.print("Error sending to server: ");
    Serial.println(httpResponseCode);
  }
  
  http.end();
}