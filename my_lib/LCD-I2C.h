#ifndef _LCD_I2C_
#define _LCD_I2C_

/*
 * This module is for the 16*2 LCD module that uses the I2C communication protocol.
 * The wiring schema for this device is quite tedious. Thus, this module assumes that the
 * LCD display is using an IO expander to simplify connection. There are various such devices around 
 * such as PCF8574 IO expander. LCD displays with such expanders already soldered are also available
 * on the market.
 * The main display manipulation is done via a library of choice
 *
 * The connections for the SDA and SCL pins of the IO expanders are:
 * - Arduino UNO, Nano, Pro, Mini: SDA (A4), SCL(A5)
 * - Arduino Mega: SDA (20), SCL (21)
 * - Arduino Micro: SDA (2), SCL (3)
 * */

#include <Wire.h>

namespace my_lib {
  /*
   * Find the address of the display on the I2C bus of the board. This is a utility function for some of the libraries.
   * Recursive calls with the output of preceeding calls passed as the input for the subsequent calls may be used to 
   * find all of the displays connected to the board.
   * Before calling this function, Wire.begin() must be called.
   * */
  int find_lcd_i2c_address(byte begin = 0) {
    byte err, addr = begin + 1;
    for (; addr < 127; addr++) {
      Wire.beginTransmission(addr);
      err = Wire.endTransmission();
      
      if (err == 0)
        return addr;
    }
    return -1;
  }
};

#endif
