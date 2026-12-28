#ifndef _SWITCH_
#define _SWITCH_

// For any kind of switch (GND to a pin)

namespace my_lib {
  class Switch {
    uint8_t pin;
    bool stable = false, last = false;
    unsigned long changedAt = 0;

  public:
    Switch(uint8_t p) : pin(p) {}
    
    void setupSwitch() { 
      pinMode(pin, INPUT_PULLUP); 
    }
    
    // Switches have the nature of oscillating.
    // The contacts of the switch bounce after making contact which takes time to stablize.
    // The following function takes that into account (This is the DEBOUNCED logic used in many places)
    bool closed() {
      bool now = digitalRead(pin) == LOW;
      if (now != last) {
        last = now; 
        changedAt = millis(); 
      }
      
      if (millis() - changedAt > 30) 
        stable = now;
      return stable;
    }

    // true once per new closing
    bool pressed() {
      bool before = stable;
      return closed() && !before;
    }
  };
}
#endif
