#include <HC-SR04.h>
#include <StationNet.h>

const float SENSOR_HEIGHT_CM = 180;  // sensor to riverbed

my_lib::HCSR04 sonar(5, 18);  // trig, echo (echo needs a voltage divider)
my_lib::StationNet net("flood", 52);

float level = 0, oldLevel = 0, rise = 0;
bool ok = false, haveOld = false;
unsigned long lastRead = 0, lastRise = 0;

String report() {
  return String("\"ok\":") + (ok ? "true" : "false") +
    ",\"data\":{\"level_cm\":" + (ok ? String(level, 1) : String("null")) +
    ",\"rise_cm_per_min\":" + String(rise, 1) + "}";
}

void setup() {
  sonar.setupSensor();
  net.begin(report);
}

void loop() {
  net.loop();
  if (millis() - lastRead < 1000) return;
  lastRead = millis();

  float d = sonar.getDistanceInCmMedian();
  ok = d >= 0;  // false also when out of the 2-200 cm range
  if (!ok) { 
    haveOld = false; 
    rise = 0; 
    return; 
  }
  
  level = SENSOR_HEIGHT_CM - d;

  if (!haveOld) { 
    oldLevel = level; 
    haveOld = true; 
    lastRise = millis(); 
  } else if (millis() - lastRise >= 60000) {
    rise = level - oldLevel;
    oldLevel = level;
    lastRise = millis();
  }
}
