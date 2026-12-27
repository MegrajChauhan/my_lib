#ifndef _L298N_
#define _L298N_

#include <Arduino.h>

/*
 * The red L298N motor driver board, for DC motors. One object drives ONE motor (one channel),
 * so create two objects for two motors. The L293D works with the same three signals.
 *
 * - IN1, IN2 choose the direction.
 * - EN sets the speed through PWM. By default, the motor driver has its ENA/ENB pins connected
 *   to the +5V source making the motors spin at full speed. If you want to control the speed,
 *   remove the jumper on ENA/ENB and use a PWM pin (3, 5, 6, 9, 10, 11 on the Uno). In case
 *   of speed control, set custom_en to true.  
 * - The motor needs its own supply. Connect the supply GND to the board GND.
 * */

#define DEFAULT_MOTOR_IN1_PIN 6
#define DEFAULT_MOTOR_IN2_PIN 7

namespace my_lib {
  class L298N {
    uint8_t en = 255;
    uint8_t in1 = DEFAULT_MOTOR_IN1_PIN;
    uint8_t in2 = DEFAULT_MOTOR_IN2_PIN;
    bool custom_en = false;

    void drive(uint8_t a, uint8_t b, uint8_t speed) {
      digitalWrite(in1, a);
      digitalWrite(in2, b);
      if (custom_en)
       analogWrite(en, speed);
    }

    public:

    L298N() = default;

    L298N(uint8_t _in1, uint8_t _in2): in1(_in1), in2(_in2) {} 

    L298N(uint8_t _en, uint8_t _in1, uint8_t _in2): en(_en), in1(_in1), in2(_in2) {
      custom_en = true;
    }

    void setupMotor() {
      if (custom_en)
        pinMode(en, OUTPUT);
      pinMode(in1, OUTPUT);
      pinMode(in2, OUTPUT);
      stop();
    }

    // speed: 0 to 255
    void forward(uint8_t speed = 255) {
      drive(HIGH, LOW, speed); 
    }

    void backward(uint8_t speed = 255) {
      drive(LOW, HIGH, speed); 
    }

    void stop() { 
      drive(LOW, LOW, 0); 
    }

    void brake() { 
      drive(LOW, LOW, 255); 
    }
  };
};

#endif
