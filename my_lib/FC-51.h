#ifndef _FC_51_
#define _FC_51_

// The generic IR sensor module found in Nepal for object detection

#define DEFAULT_SIGNAL_PIN 9

namespace my_lib {
class FC51 {
  uint8_t signal_pin = DEFAULT_SIGNAL_PIN;

 public:

    FC51() = default;

    FC51(uint8_t pin): signal_pin(pin) {}

    void setupSensor() {
      pinMode(signal_pin, INPUT);
    }

    bool isObjectNear() {
      return (digitalRead(signal_pin) == 1);
    }
  };
};

#endif
