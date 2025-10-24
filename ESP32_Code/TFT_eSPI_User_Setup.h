// User_Setup.h for TFT_eSPI with RecyFi Hardware
// Copy this file to your TFT_eSPI library folder and replace existing User_Setup.h

#ifndef _USER_SETUP_H_
#define _USER_SETUP_H_

// Driver for ST7796 display
#define ST7796_DRIVER

// ESP32 Dev Kit 1 specific
#define ESP32_DEVKIT1

// Display dimensions
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

// ESP32 pins for RecyFi TFT wiring
#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS    5
#define TFT_DC    2
#define TFT_RST   4

// SPI frequency
#define SPI_FREQUENCY 27000000

// Font selection
#define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2  // Font 2. Small 16 pixel high font, needs ~3534 bytes in FLASH
#define LOAD_FONT4  // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH
#define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH
#define LOAD_FONT7  // Font 7. 7 segment 48 pixel font, needs ~2438 bytes in FLASH
#define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH
#define LOAD_GFXFF  // FreeFonts. Include access to the FreeType font collection

// SPI port sharing
#define SPI_BUSY_CHECK

#endif