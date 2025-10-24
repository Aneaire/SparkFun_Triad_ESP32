# RecyFi Complete System - Setup Guide

## 🎯 **System Overview**
Complete ESP32-based plastic detection and recycling system with:
- **AS7265x Spectral Sensor** for plastic identification
- **Dual Ultrasonic Sensors** for object detection
- **TFT Display** for user interface
- **Servo Motor** for bin control
- **Dual Buzzer** for audio feedback
- **WiFi Integration** for RecyFi network

## 🔧 **Hardware Wiring**

### **ESP32 Dev Kit 1 Pin Configuration**

#### **AS7265x Spectral Sensor**
```
AS7265x Pin → ESP32 Pin
VIN         → 3.3V
GND         → GND
SDA         → D21
SCL         → D22
INT         → (not used)
RST         → (not used)
```

#### **Servo Motor**
```
Servo Pin → D13
VCC       → 5V
GND       → GND
```

#### **Ultrasonic Sensors**
```
Ultrasonic 1 (Below Bin):
Trig → D27
Echo → D14
VCC  → 5V
GND  → GND

Ultrasonic 2:
Trig → D25
Echo → D26
VCC  → 5V
GND  → GND
```

#### **TFT Display**
```
TFT Pin → ESP32 Pin
VCC      → 3.3V
GND      → GND
CS       → D5
RESET    → D4
DC/RS    → D2
SDI      → D23
SCK      → D18
```

#### **Buzzer**
```
Buzzer 1 → D33
Buzzer 2 → D32
VCC      → 3.3V
GND      → GND
```

## 💻 **Software Setup**

### **1. Arduino IDE Configuration**
1. Install Arduino IDE 2.0+
2. Add ESP32 Board Support:
   - File → Preferences → Additional Boards Manager URLs
   - Add: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
3. Install ESP32 Boards:
   - Tools → Board → Boards Manager → Search "ESP32" → Install
4. Select Board: "ESP32 Dev Module"

### **2. Required Libraries**
Install these libraries via Sketch → Include Library → Manage Libraries:

```
- SparkFun AS7265x Library
- TFT_eSPI (by Bodmer)
- Servo (built-in)
- WiFi (built-in)
- HTTPClient (built-in)
```

### **3. TFT_eSPI Configuration**
After installing TFT_eSPI, edit the library configuration:
1. Find TFT_eSPI library folder
2. Open `User_Setup.h`
3. Uncomment/modify these lines:
```cpp
#define ESP32_DEVKIT1
#define TFT_WIDTH  240
#define TFT_HEIGHT 320
#define ST7796_DRIVER
#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS    5
#define TFT_DC    2
#define TFT_RST   4
```

## 🚀 **System Features**

### **Detection Sequence**
1. **Object Detection**: Ultrasonic sensors detect plastic insertion
2. **Visual Alert**: "PLASTIC DETECTED!" on TFT display
3. **Audio Feedback**: Buzzer plays detection melody
4. **Spectral Analysis**: AS7265x captures 18-channel spectrum
5. **Plastic Classification**: ML model identifies plastic type
6. **Servo Action**: Bin opens to accept plastic
7. **WiFi Grant**: Server notified, WiFi access granted
8. **Reset**: Servo returns to original position after 3 seconds

### **Display States**
- **Welcome Screen**: "RecyFi Ready - Insert Bottle"
- **Detection Screen**: "PLASTIC DETECTED! - Analyzing..."
- **Result Screen**: Shows plastic type + "WiFi Access Granted"
- **Error Screen**: System errors and troubleshooting

### **Audio Feedback**
- **Startup**: 3-beep test sequence
- **Detection**: 4-note melody (C-E-G-C)
- **Error**: Continuous tone for system faults

## 📊 **Plastic Detection Logic**

### **Spectral Channel Processing**
```cpp
// 18 Channels (410-940nm)
Environmental Index: Channels 0-3 (410-485nm, Blue spectrum)
LDIR Index: Channels 4-7 (510-585nm, Green-Yellow spectrum)  
FTIR Index: Channels 8-11 (610-680nm, Red spectrum)
```

### **Classification Algorithm**
- **Euclidean Distance** matching against trained signatures
- **Confidence Scoring** for reliability assessment
- **5 Plastic Types**: PA, PE, PP, PS, PVC

### **Detection Thresholds**
- **Object Detection**: < 20cm distance on ultrasonic sensors
- **Confidence Threshold**: > 0.25 for valid detection
- **Servo Timing**: 3-second hold before reset

## 🔧 **Installation & Testing**

### **1. Hardware Assembly**
1. Mount ESP32 in control enclosure
2. Connect AS7265x sensor at bin entrance
3. Install ultrasonic sensors (below + above bin)
4. Mount TFT display for user visibility
5. Install servo for bin lid mechanism
6. Connect buzzers for audio feedback
7. Provide proper power (5V for servo/sensors, 3.3V for logic)

### **2. Software Upload**
1. Open `RecyFi_Complete_System.ino` in Arduino IDE
2. Update WiFi credentials:
```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```
3. Update server URL:
```cpp
const char* serverUrl = "http://your-recyfi-server.com/api/plastic-detect";
```
4. Select Board: "ESP32 Dev Module"
5. Upload to ESP32

### **3. System Testing**
1. **Power On Test**: Verify startup sequence and display
2. **Sensor Test**: Check ultrasonic distance readings
3. **Spectral Test**: Verify AS7265x communication
4. **Display Test**: Confirm all screens work properly
5. **Servo Test**: Validate bin opening/closing
6. **Integration Test**: Complete plastic detection workflow

## 📱 **WiFi Integration**

### **Server Communication**
```json
{
  "plastic_type": "PE",
  "device_id": "recyfi_esp32_001",
  "confidence": 0.342,
  "timestamp": "2025-10-24T17:30:00Z"
}
```

### **API Endpoints**
- **POST /api/plastic-detect**: Report plastic detection
- **GET /api/status**: System status check
- **POST /api/wifi-grant**: Grant WiFi access to user

## 🔧 **Troubleshooting**

### **Common Issues**

#### **Sensor Not Detected**
```
ERROR: AS7265x sensor not connected!
```
**Solutions**:
- Check I2C wiring (SDA=D21, SCL=D22)
- Verify 3.3V power supply
- Check for I2C address conflicts

#### **Display Not Working**
```
Black screen or garbled text
```
**Solutions**:
- Verify TFT_eSPI configuration
- Check display wiring (CS=D5, DC=D2, etc.)
- Ensure proper power (3.3V)

#### **Servo Not Moving**
```
Servo stays at 90° position
```
**Solutions**:
- Check servo wiring (D13)
- Verify 5V power supply
- Test servo with simple sweep code

#### **False Detections**
```
"PLASTIC DETECTED!" when no object present
```
**Solutions**:
- Adjust ultrasonic threshold (currently 20cm)
- Check for sensor interference
- Calibrate distance readings

### **Debug Mode**
Add serial output for troubleshooting:
```cpp
#define DEBUG_MODE true

#if DEBUG_MODE
  Serial.print("Debug: ");
  Serial.println(debugMessage);
#endif
```

## 📈 **Performance Monitoring**

### **Key Metrics**
- **Detection Accuracy**: Plastic type identification rate
- **False Positive Rate**: Incorrect detections per hour
- **Response Time**: Time from detection to classification
- **System Uptime**: Continuous operation time

### **Data Logging**
```cpp
// Log detection events
void logDetection(int plasticType, float confidence) {
  Serial.print("LOG: ");
  Serial.print(millis());
  Serial.print(",");
  Serial.print(plasticNames[plasticType]);
  Serial.print(",");
  Serial.println(confidence, 3);
}
```

## 🔄 **Maintenance**

### **Regular Tasks**
1. **Clean Sensor Window**: Keep AS7265x lens clean
2. **Calibrate Ultrasonic**: Verify distance readings
3. **Check Servo**: Ensure smooth operation
4. **Update WiFi**: Maintain network connectivity
5. **Monitor Battery**: Check power supply levels

### **Model Updates**
1. **Collect New Data**: Gather real-world spectral readings
2. **Retrain Model**: Update Python training with new samples
3. **Update Signatures**: Modify `initializeModel()` function
4. **Redeploy**: Upload updated code to ESP32

## 🎉 **System Ready!**

Your complete RecyFi system is now ready for deployment:
- ✅ **Real-time plastic detection**
- ✅ **Automatic bin control**
- ✅ **User interface display**
- ✅ **Audio/visual feedback**
- ✅ **WiFi network integration**
- ✅ **Server communication**

Deploy in your recycling location and start providing WiFi access in exchange for plastic recycling! 🌱♻️