#ifndef _RELAY_
#define _RELAY_

#include <Arduino.h>

/*
 * The generic relay modules found in Nepal (blue box relay on a small board with 1/2/4/8 channels).
 * Most of these modules are active LOW. Some are not, so
 * pass `false` for active_low if your relay behaves the other way around.
 * Multi channel modules: create one object per channel.
 * */

#define DEFAULT_RELAY_PIN 4

namespace my_lib {
  class Relay {
    uint8_t pin = DEFAULT_RELAY_PIN;
    bool active_low = true;
    bool state = false;

    public:

    Relay() = default;

    Relay(uint8_t _pin, bool _active_low = true): pin(_pin), active_low(_active_low) {}

    void setupRelay() {
      off(); // set the level before enabling output, so the relay does not click on at boot
      pinMode(pin, OUTPUT);
    }

    void on() {
      digitalWrite(pin, active_low? LOW: HIGH);
      state = true;
    }

    void off() {
      digitalWrite(pin, active_low? HIGH: LOW);
      state = false;
    }

    void toggle() {
      if (state) off();
      else on();
    }

    bool isOn() {
      return state;
    }
  };
};

#endif
