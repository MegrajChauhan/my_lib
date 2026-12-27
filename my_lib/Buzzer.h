#ifndef _BUZZER_
#define _BUZZER_

#include <Arduino.h>
#include <Relay.h>

/*
 * Two kinds of buzzers:
 * - Buzzer: the small one powered directly by the board.
 *     "Active" buzzers beep on their own when powered.
 *     "Passive" buzzers need a frequency.
 * - Siren: the big one, which has its own power supply and is switched by a relay.
 *
 * Keep in mind that the tone() function messes with some PWM pins on Uno.
 * Some small buzzer modules are active LOW. Pass `true` for active_low for those.
 * */

#define DEFAULT_BUZZER_PIN 5

namespace my_lib {
  class Buzzer {
    uint8_t pin = DEFAULT_BUZZER_PIN;
    bool active_low = false;

    public:

    Buzzer() = default;

    Buzzer(uint8_t _pin, bool _active_low = false): pin(_pin), active_low(_active_low) {}

    void setupBuzzer() {
      off();
      pinMode(pin, OUTPUT);
    }

    void on() { 
      digitalWrite(pin, active_low? LOW: HIGH); 
    }

    void off() { 
      digitalWrite(pin, active_low? HIGH: LOW); 
    }

    // blocks while beeping (active buzzers)
    void beep(uint8_t times = 1, unsigned long duration_ms = 100) {
      for (uint8_t i = 0; i < times; i++) {
        on();
        delay(duration_ms);
        off();
        delay(duration_ms);
      }
    }

    // For passive buzzers
    void playTone(unsigned int frequency) { tone(pin, frequency); }

    // passive buzzers
    void stopTone() {
      noTone(pin);
      off();
    }
  };

  class Siren: public Relay {
    public:

    using Relay::Relay;

    // blocks while sounding
    void sound(unsigned long duration_ms) {
      on();
      delay(duration_ms);
      off();
    }
  };
};

#endif
