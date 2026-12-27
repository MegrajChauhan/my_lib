#ifndef _28BYJ_48_
#define _28BYJ_48_

#include <Arduino.h>

/*
 * The 28BYJ-48 generic stepper motor with a ULN2003 driver board.
 * Stepper moves in small fixed steps, so it can be turned by an exact amount.
 * About 4096 half steps makes one turn (360 degrees) of the output shaft (may vary slightly).
 * */

#define STEPS_PER_TURN_28BYJ 4096L

namespace my_lib {
  class Stepper28BYJ48 {
    uint8_t pins[4] = {8, 9, 10, 11}; // IN1-IN4 all of the pins
    uint8_t phase = 0;

    void write(uint8_t mask) {
      for (uint8_t i = 0; i < 4; i++)
        digitalWrite(pins[i], (mask >> i) & 1);
    }

    public:

    Stepper28BYJ48() = default;

    Stepper28BYJ48(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4): pins{in1, in2, in3, in4} {}

    /*
     * Prepare the motor for action
     * */
    void setupMotor() {
      for (uint8_t i = 0; i < 4; i++)
        pinMode(pins[i], OUTPUT);
      release();
    }

    /*
     * Take some steps as specified by 'steps'. If 'steps' is +ve, the stepper will rotate
     * along one direction else the other.
     * The delay represents how much the board should wait per step.
     * Since it takes time for the stepper to respond to any command, delay_us should be 
     * sufficient enough.
     * */
    void step(long steps, unsigned int delay_us = 1200) {
      static const uint8_t sequence[8] = {0x1, 0x3, 0x2, 0x6, 0x4, 0xC, 0x8, 0x9};
      int8_t dir = steps > 0? 1: -1;
      for (long left = abs(steps); left > 0; left--) {
        phase = (phase + dir + 8) % 8;
        write(sequence[phase]);
        delayMicroseconds(delay_us);
      }
    }

    /*
     * Same as a call to step but this allows for the use of degrees.
     * */
    void rotate(int degrees) { 
      step(degrees * STEPS_PER_TURN_28BYJ / 360); 
    }

    /*
     * This effectively cuts off the current to the coil of the stepper.
     * The docs say that it may heat-up after a while so this reduces it? Idk.
     * */
    void release() { 
      write(0); 
    }
  };
};

#endif
