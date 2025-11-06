/**
  \file Impression5-GenomeMap-Demo.ino
  \brief Main Arduino sketch for Impression 5s Genome Migration Map Interactive Game.
  \remarks Comments are implemented with Doxygen Markdown format
  \author  Michael Flaga, michael@flaga.net
*/

// ========== Utility Macros ==========
#define LENGTH_OF_ARRAY(x) ((sizeof(x)/sizeof(x[0])))

// ========== Includes ==========
#include <Wire.h>
#include <Adafruit_NeoPixel.h>
#include "tpad.h"

// ========== Platform-Specific Configuration ==========
#if defined(__AVR_ATmega2560__)
  #define NUMPIXELS      1389  // Full installation LED count
  #define NEOPIXEL_PIN   11    // NeoPixel data pin
  #define TARGET_PAD     4     // Touch pad ID for interaction
  #define MPR121_IRQ_PIN 12    // Interrupt pin for MPR121
#elif defined(__AVR_ATmega32U4__)
  #define NUMPIXELS      32    // Demo board LED count
  #define NEOPIXEL_PIN   6     // NeoPixel data pin
  #define TARGET_PAD     12    // Touch pad ID for interaction
  #define MPR121_IRQ_PIN 7     // Interrupt pin for MPR121
#endif

// ========== Color Definitions ==========
// RGB color constants for default segment colors
const uint8_t COLOR_AMBER_R     = 122;
const uint8_t COLOR_AMBER_G     = 40;
const uint8_t COLOR_AMBER_B     = 5;

const uint8_t COLOR_PINK_R      = 244;
const uint8_t COLOR_PINK_G      = 11;
const uint8_t COLOR_PINK_B      = 146;

const uint8_t COLOR_OFFWHITE_R  = 181;
const uint8_t COLOR_OFFWHITE_G  = 74;
const uint8_t COLOR_OFFWHITE_B  = 143;

const uint8_t COLOR_RED_R       = 255;
const uint8_t COLOR_RED_G       = 0;
const uint8_t COLOR_RED_B       = 0;

const uint8_t COLOR_BLUE_R      = 0;
const uint8_t COLOR_BLUE_G      = 0;
const uint8_t COLOR_BLUE_B      = 255;

const uint8_t COLOR_GREEN_R     = 0;
const uint8_t COLOR_GREEN_G     = 255;
const uint8_t COLOR_GREEN_B     = 0;

const uint8_t COLOR_BLACK_R     = 0;
const uint8_t COLOR_BLACK_G     = 0;
const uint8_t COLOR_BLACK_B     = 0;

// ========== LED Segment Structure ==========
/**
 * @brief Structure defining an LED segment on the NeoPixel strip
 */
struct Segment {
  uint8_t  id;           // Segment identifier
  uint16_t ledCount;     // Number of LEDs in this segment
  uint16_t startPos;     // Starting LED position (calculated in setup)
  uint16_t endPos;       // Ending LED position (calculated in setup)
};

// Segment definitions - LED positions calculated during setup
Segment segments[] = {
  { 0, 16, 0, 0 },  // Main segment (16 LEDs)
  { 1,  4, 0, 0 },  // Segment 1 (4 LEDs)
  { 2,  4, 0, 0 },  // Segment 2 (4 LEDs)
  { 3,  4, 0, 0 },  // Segment 3 (4 LEDs)
  { 4,  4, 0, 0 },  // Segment 4 (4 LEDs)
};

// ========== Global Objects ==========
Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUMPIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);
tpad touchPad;


// ========== Helper Functions ==========

/**
 * @brief Set a range of LEDs to a specific color (does not call show())
 * @param startPos First LED index
 * @param endPos Last LED index (inclusive)
 * @param r Red value (0-255)
 * @param g Green value (0-255)
 * @param b Blue value (0-255)
 */
void setLEDRange(uint16_t startPos, uint16_t endPos, uint8_t r, uint8_t g, uint8_t b) {
  uint32_t color = strip.Color(r, g, b);
  for (uint16_t i = startPos; i <= endPos; i++) {
    strip.setPixelColor(i, color);
  }
}

/**
 * @brief Set all LEDs to a specific color (does not call show())
 * @param r Red value (0-255)
 * @param g Green value (0-255)
 * @param b Blue value (0-255)
 */
void setAllLEDs(uint8_t r, uint8_t g, uint8_t b) {
  setLEDRange(0, NUMPIXELS - 1, r, g, b);
}

/**
 * @brief Display a solid color on all LEDs with a delay
 * @param r Red value (0-255)
 * @param g Green value (0-255)
 * @param b Blue value (0-255)
 * @param delayMs Delay duration in milliseconds
 */
void showColorWithDelay(uint8_t r, uint8_t g, uint8_t b, uint16_t delayMs) {
  setAllLEDs(r, g, b);
  strip.show();
  delay(delayMs);
}

/**
 * @brief Restore all segments to their default colors
 */
void restoreDefaultColors() {
  setLEDRange(segments[0].startPos, segments[0].endPos, COLOR_AMBER_R, COLOR_AMBER_G, COLOR_AMBER_B);
  setLEDRange(segments[1].startPos, segments[1].endPos, COLOR_PINK_R, COLOR_PINK_G, COLOR_PINK_B);
  setLEDRange(segments[2].startPos, segments[2].endPos, COLOR_OFFWHITE_R, COLOR_OFFWHITE_G, COLOR_OFFWHITE_B);
  setLEDRange(segments[3].startPos, segments[3].endPos, COLOR_RED_R, COLOR_RED_G, COLOR_RED_B);
  setLEDRange(segments[4].startPos, segments[4].endPos, COLOR_BLUE_R, COLOR_BLUE_G, COLOR_BLUE_B);
  strip.show();
}

/**
 * @brief Calculate LED positions for all segments
 */
void calculateSegmentPositions() {
  uint16_t currentPos = 0;

  for (uint8_t i = 0; i < LENGTH_OF_ARRAY(segments); i++) {
    segments[i].startPos = currentPos;
    segments[i].endPos = currentPos + segments[i].ledCount - 1;
    currentPos += segments[i].ledCount;

    Serial.print(F("Segment "));
    Serial.print(segments[i].id);
    Serial.print(F(": LEDs "));
    Serial.print(segments[i].startPos);
    Serial.print(F(" to "));
    Serial.println(segments[i].endPos);
  }
}

/**
 * @brief Run LED self-test sequence (Red, Green, Blue, Off)
 */
void runLEDSelfTest() {
  const uint16_t TEST_DELAY = 250;

  Serial.println(F("LED Self-Test: RED"));
  showColorWithDelay(COLOR_RED_R, COLOR_RED_G, COLOR_RED_B, TEST_DELAY);

  Serial.println(F("LED Self-Test: GREEN"));
  showColorWithDelay(COLOR_GREEN_R, COLOR_GREEN_G, COLOR_GREEN_B, TEST_DELAY);

  Serial.println(F("LED Self-Test: BLUE"));
  showColorWithDelay(COLOR_BLUE_R, COLOR_BLUE_G, COLOR_BLUE_B, TEST_DELAY);

  Serial.println(F("LED Self-Test: OFF"));
  showColorWithDelay(COLOR_BLACK_R, COLOR_BLACK_G, COLOR_BLACK_B, TEST_DELAY);
}

/**
 * @brief Arduino setup function - runs once at startup
 */
void setup() {
  // Initialize serial communication
  Serial.begin(115200);
  // Uncomment next line to wait for serial connection (useful for Leonardo/32U4)
  // while (!Serial);

  Serial.println(F("========================================"));
  Serial.println(F("Impression5 Genome Map Demo v2.2"));
  Serial.println(F("========================================"));

  // Initialize I2C communication
  Serial.println(F("Initializing I2C..."));
  Wire.begin();

  // Initialize touch pad system
  Serial.println(F("Initializing touch pads..."));
  touchPad.begin(MPR121_IRQ_PIN);

  // Calculate LED segment positions
  Serial.println(F("Calculating segment positions..."));
  calculateSegmentPositions();

  // Initialize NeoPixel strip
  Serial.println(F("Initializing NeoPixels..."));
  strip.begin();
  strip.show();  // Ensure all pixels start off

  // Run self-test sequence
  Serial.println(F("Running LED self-test..."));
  runLEDSelfTest();

  // Display default segment colors
  Serial.println(F("Setting default colors..."));
  restoreDefaultColors();

  Serial.println(F("Setup complete - entering main loop"));
  Serial.println(F("========================================"));
}

/**
 * @brief Arduino main loop - runs continuously
 *
 * Monitors touch pad for interactions and updates LED display accordingly:
 * - On touch: All LEDs turn off, then main segment turns green
 * - On release: All segments return to default colors
 */
void loop() {
  // Scan touch pads for target button events
  int touchEvent = touchPad.scan(TARGET_PAD);

  if (touchEvent > 0) {
    // Touch event detected
    Serial.print(F("Pad "));
    Serial.print(touchEvent);
    Serial.println(F(" touched"));

    // Check if it's the target pad
    if (touchEvent == TARGET_PAD) {
      // Turn all LEDs off
      setAllLEDs(COLOR_BLACK_R, COLOR_BLACK_G, COLOR_BLACK_B);

      // Light up main segment (segment 0) in green
      setLEDRange(segments[0].startPos, segments[0].endPos,
                  COLOR_GREEN_R, COLOR_GREEN_G, COLOR_GREEN_B);

      strip.show();
    }
  }
  else if (touchEvent < 0) {
    // Release event detected
    Serial.print(F("Pad "));
    Serial.print(-touchEvent);
    Serial.println(F(" released"));

    // Check if it's the target pad
    if (-touchEvent == TARGET_PAD) {
      // Restore all segments to default colors
      restoreDefaultColors();
    }
  }

  // No delay needed - touchPad.scan() is non-blocking
}
