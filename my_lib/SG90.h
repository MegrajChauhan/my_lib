#ifndef _SG90_
#define _SG90_

#include <Arduino.h>
#include <Servo.h>

/*
 * The small blue SG90 servo motor: turns to a given angle (0 to 180) and holds it.
 * the Servo library disables PWM on pins 9 and 10 of the Uno.
 * */

#define DEFAULT_SERVO_PIN 3

namespace my_lib {
  class SG90 {
    uint8_t pin = DEFAULT_SERVO_PIN;
    Servo servo;

    public:

    SG90() = default;

    SG90(uint8_t _pin): pin(_pin) {}

    void setupMotor() { 
      servo.attach(pin); 
    }

    void setAngle(int angle) { 
      servo.write(constrain(angle, 0, 180)); 
    }
  };
};

#endif
