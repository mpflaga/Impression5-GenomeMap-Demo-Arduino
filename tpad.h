/**
 * @file tpad.h
 * @brief Touch pad abstraction layer for MPR121 capacitive touch sensors
 * @author Michael Flaga, michael@flaga.net
 */

#ifndef TPAD_H
#define TPAD_H

#include "MPR121.h"

// ========== Configuration Constants ==========
#ifndef LENGTH_OF_ARRAY
  #define LENGTH_OF_ARRAY(x) ((sizeof(x)/sizeof(x[0])))
#endif

// Enable debug output (0 = disabled, 1 = enabled)
#define TPAD_DEBUG_LEVEL 0

#if TPAD_DEBUG_LEVEL
  #define TPAD_DEBUG_PRINT(x) Serial.print(x)
  #define TPAD_DEBUG_PRINTLN(x) Serial.println(x)
#else
  #define TPAD_DEBUG_PRINT(x)
  #define TPAD_DEBUG_PRINTLN(x)
#endif

// Number of electrodes per MPR121 chip
static const uint8_t NUM_ELECTRODES = 12;

// ========== Data Structures ==========

/**
 * @brief Configuration structure for a single MPR121 chip
 */
struct MPR121Config {
  MPR121_t device;                          // MPR121 device instance
  uint8_t address;                          // I2C address (0x5A-0x5D)
  uint8_t touchThreshold[NUM_ELECTRODES];   // Touch detection thresholds
  uint8_t releaseThreshold[NUM_ELECTRODES]; // Release detection thresholds
  uint8_t identifier[NUM_ELECTRODES];       // Unique identifier for each electrode
};

// ========== Touch Pad Class ==========

/**
 * @class tpad
 * @brief Touch pad manager for one or more MPR121 capacitive touch sensors
 *
 * Handles initialization and scanning of MPR121 touch sensor chips.
 * Supports 1 chip (demo) or up to 4 chips (full installation).
 */
class tpad {
  public:
    /**
     * @brief Constructor
     */
    tpad();

    /**
     * @brief Destructor
     */
    ~tpad();

    /**
     * @brief Initialize all MPR121 chips
     * @param irqPin Digital pin connected to MPR121 interrupt line
     */
    void begin(uint8_t irqPin);

    /**
     * @brief Scan all touch pads for events on target button
     * @param targetButton Identifier of the button to monitor
     * @return Positive value if button touched, negative if released, 0 if no event
     */
    int scan(uint8_t targetButton);

  private:
    uint8_t interruptPin;  // Interrupt pin for MPR121 chips

    // MPR121 device instances
    MPR121_t mpr121A;
#if defined(__AVR_ATmega2560__)
    MPR121_t mpr121B;  // Additional chips for full installation
    MPR121_t mpr121C;  // (up to 4 chips on single I2C bus)
    MPR121_t mpr121D;
#endif

// ========== Platform-Specific Chip Configuration ==========

#if defined(__AVR_ATmega32U4__)
    // Demo configuration: Single MPR121 chip with 12 electrodes
    MPR121Config chips[1] = {
      {
        mpr121A,
        0x5A,  // I2C address
        // Touch thresholds (lower = more sensitive)
        {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10},
        // Release thresholds (must be < touch threshold)
        { 5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5},
        // Electrode identifiers (1-12)
        { 1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12}
      }
    };

#elif defined(__AVR_ATmega2560__)
    // Full installation: Four MPR121 chips (48 total electrodes)
    MPR121Config chips[4] = {
      // Chip 0 (0x5A) - Geographic regions
      {
        mpr121A,
        0x5A,
        {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10},  // Touch thresholds
        { 5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5},  // Release thresholds
        // Identifiers: [AUS, SE_ASIA, n/a, n/a, n/a, India, Kazak, Asia, Korea, Japan, China, PacIsl]
        { 4, 26,  0,  0,  0, 16, 18,  3, 19, 17, 12, 24}
      },
      // Chip 1 (0x5B)
      {
        mpr121B,
        0x5B,
        {20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20},
        {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10},
        {13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24}
      },
      // Chip 2 (0x5C)
      {
        mpr121C,
        0x5C,
        {20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20},
        {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10},
        {25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36}
      },
      // Chip 3 (0x5D)
      {
        mpr121D,
        0x5D,
        {20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20},
        {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10},
        {37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48}
      }
    };
#endif
};

#endif // TPAD_H
