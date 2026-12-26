//#define DEBUG 

#include <core.h>
#include <MatrixDisplay.h>
#include <E18-D80NK-IR.h>

/*
 * Pins are:
 * 1) For the counter display:
 *    DATA_PIN = 8, CS_PIN = 9, CLK_PIN = 10, 
 * 2) For the message display:
 *    DATA_PIN = 8, CS_PIN = 11, CLK_PIN = 10,
 * 3) Sensors pin:
 *    S1 = 4, S2 = 5, S3 = 6, S4 = 7
 * */
#define DATA_PIN 8
#define CS_PIN 9
#define CLK_PIN 10

#define COUNTER_DISPLAY_DEVICE_COUNT 4 

#define SIGNAL_1 4
#define SIGNAL_2 5
#define SIGNAL_3 6
#define SIGNAL_4 7

#define TIME_MIN_MS 15

/*
 * This wrapper will simplify things. 
 * Instead of detecting objects raw, we update the state of the sensor on each loop.
 * If the sensor is broken in each case in subsequent updates (within a specific time period), that means that something 
 * is near and standing in front. If the sensor detects different states within that time period, that means that the same something has moved
 * */
class LaneSensor {
  E18D80NK sensor;
  bool state = false;            // true = object present
  bool raw = false;              // last raw reading
  unsigned long changedAt = 0;   // when the raw reading last changed

 public:

  explicit LaneSensor(uint8_t pin) : sensor(pin) {}

  void begin() { changedAt = millis(); }

  bool update() {
    bool r = sensor.isObjectNear();
    unsigned long now = millis();

    if (r != raw) {                        // raw flipped
      raw = r;
      changedAt = now;
    }
    if (raw != state && now - changedAt >= TIME_MIN_MS) {
      state = raw;                         // stable long enough
    }
    return state;
  }

  bool present() { 
    return state; 
  }
};

class Lane {
  LaneSensor entry, exit;

  enum laneState_t {
    IDLE, GOT_ENTRY
  };

  laneState_t state = IDLE;
 public:

  Lane(uint8_t entry_P, uint8_t exit_P): entry(entry_P), exit(exit_P) {}

  void prepareLane() {
    entry.begin();
    exit.begin();
  }

  bool update() {
    bool a = entry.update();
    bool b = exit.update();
    bool ret = false; // true implying YES, someone passed through

    switch (state) {
      case IDLE:
        if (a && !b) {
          // "entry" is broken
          state = GOT_ENTRY;
        } 
        //else if (b) {
          // "exit" is broken first; this is invalid (nothing to do though)
        //}
        break;
      case GOT_ENTRY:
        if (b) {
          // "entry" then "exit"
          state = IDLE;
          ret = true;
        } else if (!a) {
          // has the person left?
          state = IDLE;
        }
        break;
    }
    return ret;
  }
};

MatrixDisplay counter_display(MD_MAX72XX::FC16_HW, DATA_PIN, CLK_PIN, CS_PIN, COUNTER_DISPLAY_DEVICE_COUNT);
Lane get_in_1(SIGNAL_1, SIGNAL_2), get_in_2(SIGNAL_3, SIGNAL_4);

uint16_t counter = 0;

void setup() {
  CORE_SETUP(9600);
  CORE_PRINTLN("Setup Done");
  counter_display.setupDisplay();
}

void updateCounter() {
  char msg[6] = {0};
  sprintf(msg, "%u", counter);
  counter_display.staticText(msg, MatrixDisplay::CENTER);
}

void loop() {
  updateCounter();

  if (get_in_1.update()) { 
    counter++;
    CORE_PRINTLN("Detected Lane 1");
  }
  if (get_in_2.update()) {
   counter++;
   CORE_PRINTLN("Detected Lane 2");
  }
}
