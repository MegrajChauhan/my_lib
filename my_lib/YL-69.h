#ifndef _YL_69_
#define _YL_69_

#include <core.h>

// variant of the HL-69 soil moisture sensor
// The usage is almost exactly the same as YL83 rain detection sensor.
// The differences are:
// During calibration, the sensing pad should be buried in dry soil and wet soil one by one.
// The sensing pad should be buried deep enough to reach the roots for the best results.

#define YL69_OUTPUT_PIN_NOT_USED 255

namespace my_lib {
  class YL69 {
    uint8_t AO = YL69_OUTPUT_PIN_NOT_USED, DO = YL69_OUTPUT_PIN_NOT_USED;
    uint8_t thrs_low = 0, thrs_high = 0; // for analog reading
    
    public:

    /*
     * configure the sensor with either of the pins. If the user does not wish to use one of the pins (at least one must be used!) just pass YL69_OUTPUT_PIN_NOT_USED
     * */
    YL69(uint8_t _ao, uint8_t _do): AO(_ao), DO(_do) {
      if (AO == YL69_OUTPUT_PIN_NOT_USED && DO == YL69_OUTPUT_PIN_NOT_USED) {
        CORE_PRINTLN("YL69 sensor: both output pins cannot be left non-configured");
        return; // remember, my_lib has no proper error handling system setup so, any subsequent calls will produce garbage result or fail after this
      }
      if (DO != YL69_OUTPUT_PIN_NOT_USED) 
        pinMode(DO, INPUT);
    }

    /*
     * If AO is used, the sensor will require a calibration. This calibration involves finding out what the pin provides as data to read during two conditions: dry and wet.
     * "min" is the reading when it is dry and "max" is the reading when its wet. This provides us a range to measure how "wet" the sensor is. Though the "wetness" is not absolute
     * and cannot be trusted fully.
     * Returns 0 on success and anything else on error (-1).
     * */
    int setup_analog_thresholds(uint8_t min, uint8_t max) {
      if (AO == YL69_OUTPUT_PIN_NOT_USED)
        return -1;
      thrs_low = min; // can be overridden
      thrs_high = max;
      return 0;
    }

    /*
     * Calibrate AO to obtain the min and max. This function requires DEBUG to be defined as it uses the serial monitor.
     * Use this call during development to calibrate the sensor then use the obtained values. 
     * */
    void calibrate_analog_pin_reading() {
      if (AO == YL69_OUTPUT_PIN_NOT_USED) {
        CORE_PRINTLN("Calibration not possible: no pin provided");
        return;
      }
      CORE_PRINTLN("Calibrating YL69 soil moisture sensor:");
      CORE_PRINTLN("Type in 'calibrate' and hit enter to begin calibration for one setting.");
      CORE_PRINTLN(" - Setting 1: Bury the sensing pad in the driest soil you have and then give the command.");
#ifdef DEBUG
      while (1) {
        CORE_PRINT("> ");
        String str = CORE_READ_STR();
        if (str.equals("calibrate")) {
          CORE_PRINTLN("Invalid command");
          break; 
        }
      }
#endif
      int dry = analogRead(AO);
      CORE_PRINTLN(" - Setting 2: Bury the sensing pad in the wettest soil you have and then give the command.");
#ifdef DEBUG
      while (1) {
        CORE_PRINT("> ");
        String str = CORE_READ_STR();
        if (str.equals("calibrate")) {
          CORE_PRINTLN("Invalid command");
          break; 
        }
      }
#endif
      int wet = analogRead(AO);
      CORE_PRINT("Calibrated: DRY (min) = ");
      CORE_PRINT(dry);
      CORE_PRINT(" and WET (max) = ");
      CORE_PRINTLN(wet);
    }

    /*
     * Probe if the soil is moist. This call uses DO.
     * -1 for error, 0 for false and 1 for true
     * */
    int isMoistDigital() {
      if (DO == YL69_OUTPUT_PIN_NOT_USED)
        return -1;
      return digitalRead(DO) == LOW? 1: 0;
    }

    /*
     * Probe if the soil is moist. This call uses AO. If thrs_low and thrs_high are set, a value between 0 and 100 is returned
     * to represent "wetness" of the soil else the raw data is sent. -1 for error.
     * */
    int isRainingAnalog() {
      if (AO == YL69_OUTPUT_PIN_NOT_USED)
        return -1;
      int raw = analogRead(AO);
      return (thrs_low == thrs_high)? raw: map(raw, thrs_low, thrs_high, 0, 100);
    }
  };
};

#endif
