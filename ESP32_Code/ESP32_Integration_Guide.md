# ESP32 Plastic Detection Integration Guide

## 🎯 Overview
This guide shows how to integrate your trained plastic detection model with the AS7265x sensor on ESP32 for the RecyFi system.

## 📋 Required Components

### Hardware
- **ESP32 Development Board**
- **SparkFun AS7265x Spectral Triad Sensor**
- **Jumper Wires** (Qwiic or breadboard)
- **LEDs** (optional, for visual feedback)
- **Breadboard** (optional)

### Software
- **Arduino IDE** (with ESP32 board support)
- **SparkFun AS7265x Library**
- **WiFi credentials** for your network

## 🔧 Hardware Setup

### I2C Connection
```
ESP32    →    AS7265x
3.3V     →    VCC
GND       →    GND
GPIO 21   →    SDA
GPIO 22   →    SCL
```

### LED Feedback (Optional)
```
ESP32 Pin 2  →  Built-in LED (Detection)
ESP32 Pin 4  →  Green LED (Success)
ESP32 Pin 5  →  Red LED (Error)
```

## 💻 Software Setup

### 1. Install Arduino IDE
1. Download Arduino IDE 2.0+
2. Add ESP32 board support:
   - File → Preferences → Additional Boards Manager URLs
   - Add: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Tools → Board → Boards Manager → Search "ESP32" → Install

### 2. Install AS7265x Library
1. Sketch → Include Library → Manage Libraries
2. Search "SparkFun AS7265x"
3. Install the library

### 3. Upload the Code
1. Copy `ESP32_Plastic_Detection.ino` to Arduino IDE
2. Select Board: "ESP32 Dev Module"
3. Update WiFi credentials
4. Upload to ESP32

## 🧠 Model Integration

### How It Works
1. **Sensor Reading**: AS7265x captures 18 spectral channels (410-940nm)
2. **Feature Extraction**: Converts channels to model input format
3. **Pattern Matching**: Compares against trained plastic signatures
4. **Classification**: Returns plastic type with confidence score

### Key Functions
```cpp
// Main detection loop
void detectPlastic(float channels[18])

// Feature extraction from sensor channels
float calculateEnvironmentalIndex(float channels[18])
float calculateLDIRIndex(float channels[18])
float calculateFTIRIndex(float channels[18])

// Distance calculation for classification
float calculateDistance(float wavenumber, float environmental, float ldir, float ftir, 
                      PlasticSignature signature)
```

## 📊 Sensor Channel Mapping

| Channel | Wavelength | Use in Model |
|---------|-------------|---------------|
| A       | 410nm       | Environmental  |
| B       | 435nm       | Environmental  |
| C       | 460nm       | Environmental  |
| D       | 485nm       | Environmental  |
| E       | 510nm       | LDIR          |
| F       | 535nm       | LDIR          |
| G       | 560nm       | LDIR          |
| H       | 585nm       | LDIR          |
| R       | 610nm       | FTIR          |
| I       | 645nm       | FTIR          |
| S       | 680nm       | FTIR          |
| J       | 705nm       | FTIR          |
| T-U-V-W | 730-860nm   | Extended range |
| K-L     | 900-940nm    | Near-IR       |

## 🚀 Deployment Steps

### 1. Basic Testing
```cpp
// Test sensor connection
if (sensor.begin() == false) {
  Serial.println("Sensor not connected!");
  while(1);
}
```

### 2. Calibration
- Place known plastic samples under sensor
- Record readings for each type
- Update model signatures if needed

### 3. Integration with RecyFi
- Connect to WiFi network
- Send detection results to server
- Grant WiFi access upon successful plastic detection

## 📈 Expected Performance

### Detection Accuracy
- **PA (Nylon)**: High confidence in visible spectrum
- **PE (Polyethylene)**: Good detection with LDIR features
- **PP (Polypropylene)**: Moderate confidence
- **PS (Polystyrene)**: Good with FTIR features
- **PVC (Polyvinylchloride)**: Reliable detection

### Confidence Thresholds
- **> 0.5**: High confidence detection
- **0.3-0.5**: Moderate confidence
- **< 0.3**: Low confidence (re-sample)

## 🔧 Troubleshooting

### Common Issues

#### Sensor Not Found
```
ERROR: Sensor not connected. Check wiring.
```
**Solution**: Check I2C connections, ensure 3.3V power

#### Low Confidence
```
Detected: PP (Confidence: 0.150)
```
**Solutions**:
- Ensure proper lighting conditions
- Clean sensor window
- Check sample positioning
- Recalibrate with new samples

#### WiFi Connection Issues
```
Failed to connect to WiFi
```
**Solutions**:
- Verify SSID and password
- Check network availability
- Move closer to router

### Debug Mode
Add serial output for debugging:
```cpp
Serial.print("Raw channels: ");
for(int i = 0; i < 18; i++) {
  Serial.print(channels[i]);
  Serial.print(",");
}
Serial.println();
```

## 📱 Mobile Integration

### Web Interface
The ESP32 can serve a simple web page for:
- Real-time detection status
- Historical detection data
- System configuration

### API Endpoints
```
GET /status  → System status and last detection
POST /calibrate → Calibrate with known sample
GET /history → Detection history
```

## 🔄 Model Updates

### Updating Signatures
1. Retrain model with new data in Python
2. Export updated signatures
3. Update `initializeModel()` function
4. Re-upload to ESP32

### OTA Updates
Implement Over-The-Air updates:
```cpp
#include <ArduinoOTA.h>
// Add OTA update capability
```

## 📋 Next Steps

1. **Install hardware** and test basic sensor readings
2. **Upload detection code** and verify classification
3. **Integrate with RecyFi server** for WiFi access
4. **Test with real plastic samples** and calibrate
5. **Deploy in recycling bin** and monitor performance

## 📞 Support

For issues:
1. Check serial monitor output
2. Verify hardware connections
3. Test with known samples
4. Review model signatures

The system is now ready for real-world plastic detection! 🎉