/*
  Simplified ESP32 Plastic Detection
  Basic version without WiFi for initial testing
*/

#include "SparkFun_AS7265X.h"
#include <math.h>

AS7265X sensor;

// LED pins
const int detectionLED = 2;  // Built-in LED
const int successLED = 4;     // Green LED
const int errorLED = 5;        // Red LED

// Simplified model structure
struct PlasticSignature {
  float env_mean, env_std;
  float ldir_mean, ldir_std;
  float ftir_mean, ftir_std;
};

// Trained signatures (simplified from our model)
PlasticSignature signatures[5];

void setup() {
  Serial.begin(115200);
  Serial.println("=== RecyFi Plastic Detection ===");
  
  // LED setup
  pinMode(detectionLED, OUTPUT);
  pinMode(successLED, OUTPUT);
  pinMode(errorLED, OUTPUT);
  
  // Initialize sensor
  if (sensor.begin() == false) {
    Serial.println("ERROR: Sensor not connected!");
    digitalWrite(errorLED, HIGH);
    while(1) delay(100);
  }
  
  Serial.println("Sensor initialized");
  initializeModel();
  
  // Ready signal
  digitalWrite(successLED, HIGH);
  delay(1000);
  digitalWrite(successLED, LOW);
  
  Serial.println("Ready for plastic detection");
}

void loop() {
  // Take measurements
  sensor.takeMeasurements();
  
  // Get channel values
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
  
  // Detect plastic
  detectPlastic(channels);
  
  delay(3000); // 3 seconds between readings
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
  
  Serial.println("Model loaded");
}

void detectPlastic(float channels[18]) {
  digitalWrite(detectionLED, HIGH);
  
  // Calculate features from sensor data
  float env = calculateEnvIndex(channels);
  float ldir = calculateLDIRIndex(channels);
  float ftir = calculateFTIRIndex(channels);
  
  // Find best match
  const char* names[] = {"PA", "PE", "PP", "PS", "PVC"};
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
  
  // Output results
  Serial.print("Raw: Env=");
  Serial.print(env, 4);
  Serial.print(" LDIR=");
  Serial.print(ldir, 4);
  Serial.print(" FTIR=");
  Serial.print(ftir, 4);
  Serial.print(" → ");
  Serial.print(names[best]);
  Serial.print(" (");
  Serial.print(confidence, 3);
  Serial.println(")");
  
  // Visual feedback
  if (confidence > 0.25) {
    digitalWrite(successLED, HIGH);
    delay(1000);
    digitalWrite(successLED, LOW);
  } else {
    digitalWrite(errorLED, HIGH);
    delay(200);
    digitalWrite(errorLED, LOW);
  }
  
  digitalWrite(detectionLED, LOW);
}

float calculateEnvIndex(float channels[18]) {
  // Blue spectrum (410-485nm)
  float sum = 0;
  for (int i = 0; i < 4; i++) {
    sum += channels[i];
  }
  return sum / 4.0;
}

float calculateLDIRIndex(float channels[18]) {
  // Green-yellow spectrum (510-585nm)
  float sum = 0;
  for (int i = 4; i < 8; i++) {
    sum += channels[i];
  }
  return sum / 4.0;
}

float calculateFTIRIndex(float channels[18]) {
  // Red spectrum (610-680nm)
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