/**
 * @file tpad.cpp
 * @brief Implementation of touch pad abstraction layer
 * @author Michael Flaga, michael@flaga.net
 */

#include "Arduino.h"
#include "tpad.h"
#include <avr/pgmspace.h>

// ========== Constructor / Destructor ==========

tpad::tpad() {
  // Constructor - no initialization needed here
}

tpad::~tpad() {
  // Destructor - no cleanup needed
}

// ========== Initialization ==========

/**
 * @brief Initialize all MPR121 touch sensor chips
 * @param irqPin Digital pin connected to MPR121 interrupt line
 *
 * Initializes each chip with its configuration, sets touch/release thresholds,
 * and performs an initial data update. Will halt execution if any chip fails.
 */
void tpad::begin(uint8_t irqPin) {
  interruptPin = irqPin;

  const uint8_t numChips = LENGTH_OF_ARRAY(chips);

  for (uint8_t chipIndex = 0; chipIndex < numChips; chipIndex++) {
    Serial.print(F("  Initializing MPR121 #"));
    Serial.print(chipIndex);
    Serial.print(F(" at I2C address 0x"));
    Serial.print(chips[chipIndex].address, HEX);
    Serial.print(F("... "));

    // Attempt to initialize the chip
    if (!chips[chipIndex].device.begin(chips[chipIndex].address)) {
      Serial.println(F("FAILED"));
      Serial.print(F("  Error: "));

      // Report specific error
      switch (chips[chipIndex].device.getError()) {
        case NO_ERROR:
          Serial.println(F("No error reported (unexpected)"));
          break;
        case ADDRESS_UNKNOWN:
          Serial.println(F("Incorrect I2C address or chip not responding"));
          break;
        case READBACK_FAIL:
          Serial.println(F("Readback verification failed"));
          break;
        case OVERCURRENT_FLAG:
          Serial.println(F("Overcurrent detected on REXT pin"));
          break;
        case OUT_OF_RANGE:
          Serial.println(F("Electrode configuration out of range"));
          break;
        case NOT_INITED:
          Serial.println(F("Device not properly initialized"));
          break;
        default:
          Serial.println(F("Unknown error"));
          break;
      }

      Serial.println(F("\n*** HALTED: Cannot continue without all touch sensors ***"));
      Serial.println(F("*** Check I2C connections and addresses ***"));

      // Flash LED if available to indicate error
      pinMode(LED_BUILTIN, OUTPUT);
      while (1) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(100);
        digitalWrite(LED_BUILTIN, LOW);
        delay(100);
      }
    }

    Serial.println(F("OK"));

    // Configure interrupt pin
    chips[chipIndex].device.setInterruptPin(interruptPin);

    // Set touch and release thresholds for each electrode
    for (uint8_t electrode = 0; electrode < NUM_ELECTRODES; electrode++) {
      // Touch threshold: lower values = more sensitive (default is 40)
      chips[chipIndex].device.setTouchThreshold(
        electrode,
        chips[chipIndex].touchThreshold[electrode]
      );

      // Release threshold: must be < touch threshold (default is 20)
      chips[chipIndex].device.setReleaseThreshold(
        electrode,
        chips[chipIndex].releaseThreshold[electrode]
      );
    }

    // Perform initial data update
    chips[chipIndex].device.updateTouchData();
  }
}

// ========== Touch Scanning ==========

/**
 * @brief Scan all touch pads for events on target button
 * @param targetButton Identifier of the button to monitor
 * @return Positive value if target button touched, negative if released, 0 if no event
 *
 * This function is non-blocking and should be called repeatedly in the main loop.
 * It checks the interrupt pin first to avoid unnecessary I2C communication.
 */
int tpad::scan(uint8_t targetButton) {
  // Quick exit if interrupt pin is high (no touch events pending)
  if (digitalRead(interruptPin)) {
    return 0;
  }

  // Check each chip for touch status changes
  const uint8_t numChips = LENGTH_OF_ARRAY(chips);

  for (uint8_t chipIndex = 0; chipIndex < numChips; chipIndex++) {
    if (!chips[chipIndex].device.touchStatusChanged()) {
      continue;  // No change on this chip, skip to next
    }

    // Update touch data from this chip
    chips[chipIndex].device.updateTouchData();

    // Check each electrode for new touch or release events
    for (uint8_t electrode = 0; electrode < NUM_ELECTRODES; electrode++) {
      uint8_t buttonId = chips[chipIndex].identifier[electrode];

      if (chips[chipIndex].device.isNewTouch(electrode)) {
        // New touch detected
        TPAD_DEBUG_PRINT(F("Chip "));
        TPAD_DEBUG_PRINT(chipIndex);
        TPAD_DEBUG_PRINT(F(" electrode "));
        TPAD_DEBUG_PRINT(electrode);
        TPAD_DEBUG_PRINT(F(" (ID "));
        TPAD_DEBUG_PRINT(buttonId);
        TPAD_DEBUG_PRINTLN(F(") touched"));

        // Return positive value if it's the target button
        if (buttonId == targetButton) {
          return targetButton;
        }
      }
      else if (chips[chipIndex].device.isNewRelease(electrode)) {
        // New release detected
        TPAD_DEBUG_PRINT(F("Chip "));
        TPAD_DEBUG_PRINT(chipIndex);
        TPAD_DEBUG_PRINT(F(" electrode "));
        TPAD_DEBUG_PRINT(electrode);
        TPAD_DEBUG_PRINT(F(" (ID "));
        TPAD_DEBUG_PRINT(buttonId);
        TPAD_DEBUG_PRINTLN(F(") released"));

        // Return negative value if it's the target button
        if (buttonId == targetButton) {
          return -targetButton;
        }
      }
    }
  }

  return 0;  // No target button event detected
}
