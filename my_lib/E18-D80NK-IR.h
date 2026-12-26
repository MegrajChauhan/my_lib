#ifndef __E18_D80NK_IR__
#define __E18_D80NK_IR__

#define DEFAULT_IR_SIGNAL_PIN 7

/*
 * The E18-D80NK industrial grade IR reflection sensor. 
 * This sensor transmits a specific frequency modulated IR signal. It, then, detects any reflections 
 * to conclude the presense of any object in front of itself.
 * Use digital pin for the signal input. 
 * */

namespace my_lib {
  class E18D80NK {
    uint8_t pin = DEFAULT_IR_SIGNAL_PIN;
 
    public:

    E18D80NK() {
      pinMode(pin, INPUT);
    }

    E18D80NK(uint8_t _pin): pin(_pin) {
      pinMode(pin, INPUT);
    }

    bool isObjectNear() {
      return digitalRead(pin) == LOW? true: false;
    }
  };
};

#endif
