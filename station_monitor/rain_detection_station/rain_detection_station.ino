#include <core.h>
#include <YL-83.h>
#include <StationNet.h>

#define RAIN_PIN 34
const int RAIN_DRY = 4095, RAIN_WET = 1200;  // calibrate

my_lib::YL83 rain(RAIN_PIN, YL83_OUTPUT_PIN_NOT_USED, true);
my_lib::StationNet net("rain", 53);

String report() {
  int w = constrain(rain.isRainingAnalog(), 0, 100);
  return String("\"ok\":true,\"data\":{\"wetness_pct\":") + String(w) + "}";
}

void setup() {
  rain.setup_analog_thresholds(RAIN_DRY, RAIN_WET);
  net.begin(report);
}

void loop() { 
  net.loop(); 
}
