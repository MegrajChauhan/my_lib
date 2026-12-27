#ifndef _SW_420_
#define _SW_420_

#include <Arduino.h>

/*
 * The generic vibration sensor module (SW-420). Only digital output is used.
 * Most modules output HIGH on vibration. Pass `LOW` as active_level if yours is inverted.
 * */

#define DEFAULT_VIBRATION_PIN 6

namespace my_lib {
  class SW420 {
    uint8_t pin = DEFAULT_VIBRATION_PIN;
    uint8_t active_level = HIGH;

    public:

    SW420() = default;

    SW420(uint8_t _pin, uint8_t _active_level = HIGH): pin(_pin), active_level(_active_level) {}

    void setupSensor() { pinMode(pin, INPUT); }

    bool isVibrating() { return digitalRead(pin) == active_level; }

    // watch the pin for window_ms and report whether any pulse was seen
    bool detectVibration(unsigned long window_ms = 50) {
      unsigned long start = millis();
      while (millis() - start < window_ms) {
        if (isVibrating())
          return true;
      }
      return false;
    }
  };
};

#endif
