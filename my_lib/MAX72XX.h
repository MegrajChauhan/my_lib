#ifndef __MAX72XX__
#define __MAX72XX__

// Must install MD_Parola and MD_MAX72XX library by majic_designs (depends on it)

// The generic DotMatrix Displays used in Nepal. 
// These displays are usually great for basic projects as they can be chained and connected cleverly to create a larger display.
// The programmer must be careful with powering these displays. Each display, no matter what, should receive its own power supply.
// The Arduino Uno R3 board, with no other component attached is able to power 2 displays connected in series at most (as per my tests).

#include <MD_MAX72xx.h>
#include <SPI.h>

// These default PINS will be used
#define DEFAULT_DATA_PIN 8
#define DEFAULT_CHIP_SELECT_PIN 9
#define DEFAULT_CLK_PIN 10

namespace my_lib {
  class MAX72XX {
    uint8_t DATA_PIN = DEFAULT_DATA_PIN;
    uint8_t CS_PIN = DEFAULT_CHIP_SELECT_PIN;
    uint8_t CLK_PIN = DEFAULT_CLK_PIN;
    uint8_t width = 0;
    MD_MAX72XX display;

    uint8_t getBitMap(char c, uint8_t size, uint8_t *buf) {
      uint8_t len = display.getChar(c, size, buf);
      return len;
    }
   
    public:
    enum alignment_t {
      LEFT, RIGHT, CENTER
    };

    MAX72XX(uint8_t devices): display(MD_MAX72XX::FC16_HW, DATA_PIN, CLK_PIN, CS_PIN, devices) {
      // The default (the device type is going to be just FC16_HW)
      width = devices * 8;
    }

    MAX72XX(MD_MAX72XX::moduleType_t type, uint8_t data_pin, uint8_t clk_pin, uint8_t cs_pin, uint8_t devices)
      : DATA_PIN(data_pin), CS_PIN(cs_pin), CLK_PIN(clk_pin), width(devices*8), display(type, DATA_PIN, CLK_PIN, CS_PIN, devices) {
    }

    void setupDisplay(uint8_t intensity = 3) {
      display.begin();
      display.control(MD_MAX72XX::INTENSITY, intensity);
      display.clear();
    }

    void setIntensity(uint8_t intensity) {
      display.control(MD_MAX72XX::INTENSITY, intensity);
    }

    // Display Scrolling Text
    void scrollText(const char* txt) {
      uint8_t bitMapBuf[8]; // the bitmap buffer for the each character
      display.clear();

      while (*txt != 0) {
        uint8_t char_width = getBitMap(*txt++, sizeof(bitMapBuf), bitMapBuf); // get the character width in terms of the number of columns that it covers

        for (uint8_t i = 0; i <= char_width; i++) {
          display.transform(MD_MAX72XX::TSL); // shift everything to the left
          if (i < char_width)
            display.setColumn(0, bitMapBuf[i]); // add each column as we go. If the entire bitmap has been written, a space is automatically added
          delay(100);
        }  
      }
      // After the text has been displayed, we should make sure that it is displayed whole
      for (uint8_t i = 0; i <= width; i++) {
        display.transform(MD_MAX72XX::TSL);
        delay(100);
      }
    }

    // Static Text
    void staticText(const char* txt, alignment_t alignment = CENTER) {
      uint8_t buf[width];     // a buffer to hold the bitmaps for all characters at once
      uint8_t bitMapBuf[8];
      uint8_t used = 0;

      for (const char* p = txt; *p != 0 && used < width; p++) {
        uint8_t w = getBitMap(*p, sizeof(bitMapBuf), bitMapBuf);

        for (uint8_t j = 0; j < w && used < width; j++)
          buf[used++] = bitMapBuf[j];

        if (used < width)
          buf[used++] = 0;    // blank column between characters
      }

      display.clear();
      switch (alignment) {
        case LEFT:
          display.setBuffer(width - 1, used, buf);
          break;
        case CENTER:
          display.setBuffer((width/2 + used/2) - 1, used, buf);
          break;
        case RIGHT:
          if (used) used--;
          display.setBuffer(used - 1, used, buf);
          break; 
      }
    }

#ifdef DEBUG
    // Test Function
    void test() {
      // Display random stuff
      uint8_t my_buf[width];

      // zigzag
      uint8_t ptr = 0;
      for (uint8_t i = 0; i < (width/16); i++) {
        uint8_t val = 0b00000001;
        for (uint8_t j = 0; j < 7; j++) {
          my_buf[ptr++] = val;
          val <<= 1;
        }
        my_buf[ptr++] = val;
        for (uint8_t j = 0; j < 7; j++) {
          my_buf[ptr++] = val;
          val >>= 1;
        }
        my_buf[ptr++] = val;
      }
      display.clear();
      display.setBuffer(width-1, width, my_buf);
      delay(2000);
    }
#endif

    void clearDisplay() {
      display.clear();
    }
  };
};

#endif
