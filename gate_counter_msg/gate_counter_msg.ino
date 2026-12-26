#define DEBUG

#include <core.h>
#include <MatrixDisplay.h>

#define DATA_PIN 8
#define CS_PIN 9
#define CLK_PIN 10

#define MSG_DISPLAY_DEVICE_COUNT 12
#define DISPLAY_MSG "WELCOME TO MADAN BHANDARI MEMORIAL ACADEMY NEPAL AGAMAN 4.0"

MatrixDisplay msg_display(MD_MAX72XX::FC16_HW, DATA_PIN, CLK_PIN, CS_PIN, MSG_DISPLAY_DEVICE_COUNT);

void setup() {
  CORE_SETUP(9600);
  CORE_PRINTLN("Setup Completed");
  msg_display.setupDisplay();
}

void loop() {
  msg_display.scrollText(DISPLAY_MSG);
}
