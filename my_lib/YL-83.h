#ifndef _YL_83_
#define _YL_83_

#include <core.h>

// variant of the FC-37 rain detection sensor

#define YL83_OUTPUT_PIN_NOT_USED 255

namespace my_lib {
  /*
   * The pins are, the ones useful to us, the Analog Pin (AO) and the digital pin (DO).
   * The YL83 rain sensor can be used to detect rain in two ways: by reading from AO pin (analog data) or by reading from the DO pin (digital data)
   * i.e there are two modes. 
   * Instead of dealing with two separate modes, we shall allow to configure what to use and what not to use
   * */
  class YL83 {
    uint8_t AO = YL83_OUTPUT_PIN_NOT_USED, DO = YL83_OUTPUT_PIN_NOT_USED;
    int thrs_low = 0, thrs_high = 0; // for analog reading
    uint8_t active = LOW;
    public:

    /*
     * configure the sensor with either of the pins. If the user does not wish to use one of the pins (at least one must be used!) just pass YL83_OUTPUT_PIN_NOT_USED
     * if the sensor is active_low then pass active_low=true (in case of using DO)
     * */
    YL83(uint8_t _ao, uint8_t _do, bool active_low): AO(_ao), DO(_do) {
      if (AO == YL83_OUTPUT_PIN_NOT_USED && DO == YL83_OUTPUT_PIN_NOT_USED) {
        CORE_PRINTLN("YL83 sensor: both output pins cannot be left non-configured");
        return; // remember, my_lib has no proper error handling system setup so, any subsequent calls will produce garbage result or fail after this
      }
      if (DO != YL83_OUTPUT_PIN_NOT_USED) 
        pinMode(DO, INPUT);
      active = (active_low)? LOW: HIGH;
    }

    /*
     * If AO is used, the sensor will require a calibration. This calibration involves finding out what the pin provides as data to read during two conditions: dry and wet.
     * "min" is the reading when it is dry and "max" is the reading when its wet. This provides us a range to measure how "wet" the sensor is. Though the "wetness" is not absolute
     * and cannot be trusted fully.
     * Returns 0 on success and anything else on error (-1).
     * */
    int setup_analog_thresholds(int min, int max) {
      if (AO == YL83_OUTPUT_PIN_NOT_USED)
        return -1;
      thrs_low = min; // can be overridden
      thrs_high = max;
      return 0;
    }

    /*
     * Calibrate AO to obtain the min and max. This function requires DEBUG to be defined as it uses the serial monitor.
     * Use this call during development to calibrate the sensor then use the obtained values. During the wet calibration, keep the sensing pad
     * at an angle to ensure that the water drips off rather than accumulate.
     * */
    void calibrate_analog_pin_reading() {
      if (AO == YL83_OUTPUT_PIN_NOT_USED) {
        CORE_PRINTLN("Calibration not possible: no pin provided");
        return;
      }
      CORE_PRINTLN("Calibrating YL83 rain sensor:");
      CORE_PRINTLN("Type in any 1 byte or just hit enter to begin calibration for one setting.");
      CORE_PRINTLN(" - Setting 1: Keep the sensing pad as dry as you can and then give the command.");
#ifdef DEBUG
      CORE_PRINT("> ");
      while (CORE_AVAILABLE() == 0) delayMicroseconds(250); 
      byte b = CORE_READ_B();
      CORE_PRINTLN("");
#endif
      int dry = analogRead(AO);
      CORE_PRINTLN(" - Setting 2: Wet the sensing pad as much as you can by dropping water and then give the command.");
#ifdef DEBUG
      CORE_PRINT("> ");
      while (CORE_AVAILABLE() == 0) delayMicroseconds(250); 
      b = CORE_READ_B();
      CORE_PRINTLN("");
#endif
      int wet = analogRead(AO);
      CORE_PRINT("Calibrated: DRY (min) = ");
      CORE_PRINT(dry);
      CORE_PRINT(" and WET (max) = ");
      CORE_PRINTLN(wet);
    }

    /*
     * Probe if it is raining. This call uses DO.
     * -1 for error, 0 for false and 1 for true
     * */
    int isRainingDigital() {
      if (DO == YL83_OUTPUT_PIN_NOT_USED)
        return -1;
      return digitalRead(DO) == active? 1: 0;
    }

    /*
     * Probe if it is raining. This call uses AO. If thrs_low and thrs_high are set, a value between 0 and 100 is returned
     * to represent "wetness" else the raw data is sent. -1 for error.
     * */
    int isRainingAnalog() {
      if (AO == YL83_OUTPUT_PIN_NOT_USED)
        return -1;
      int raw = analogRead(AO);
      return (thrs_low == thrs_high)? raw: map(raw, thrs_low, thrs_high, 0, 100);
    }
  };
};

#endif
