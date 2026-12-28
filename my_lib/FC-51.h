#ifndef _FC_51_
#define _FC_51_

// The generic IR sensor module found in Nepal for object detection

#define DEFAULT_SIGNAL_PIN 9

namespace my_lib {
class FC51 {
  uint8_t signal_pin = DEFAULT_SIGNAL_PIN;
  uint8_t active = HIGH;

 public:

    /*
     * If the sensor is active_low then set it to true
     * */
    FC51(uint8_t pin = DEFAULT_SIGNAL_PIN, uint8_t active_low = false): signal_pin(pin) {
      active = (active_low)? LOW: HIGH;
    }

    void setupSensor() {
      pinMode(signal_pin, INPUT);
    }

    bool isObjectNear() {
      return (digitalRead(signal_pin) == active);
    }
  };
};

#endif
