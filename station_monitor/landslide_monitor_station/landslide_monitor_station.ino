#include <Wire.h>
#include <core.h>
#include <MPU-6050.h>
#include <SW-420.h>
#include <YL-69.h>
#include <StationNet.h>

#define VIB_PIN 27
#define SOIL_PIN 35

const int SOIL_DRY = 3000, SOIL_WET = 1200;  // calibrate
const float SHAKE_G = 0.15;                  // calibrate

my_lib::MPU6050 mpu;
my_lib::SW420 vib(VIB_PIN);
my_lib::YL69 soil(SOIL_PIN, YL69_OUTPUT_PIN_NOT_USED, true);
my_lib::StationNet net("landslide", 51);

float bx, by, bz;          // resting gravity vector
float fx, fy, fz;          // slow average, for tilt
float peak = 0, lastPeak = 0;
unsigned long windowStart = 0, lastShake = 0;
bool shaken = false;

bool mpuPresent() {
  Wire.beginTransmission(MPU_6050_ADDR_LOW);
  return Wire.endTransmission() == 0;
}

float tiltDeg() {
  float m = sqrt(fx*fx + fy*fy + fz*fz) * sqrt(bx*bx + by*by + bz*bz);
  if (m == 0) return 0;
  return acos(constrain((fx*bx + fy*by + fz*bz) / m, -1.0f, 1.0f)) * 180.0 / PI;
}

String report() {
  int s = constrain(soil.isMoistAnalog(), 0, 100);
  return String("\"ok\":") + (mpuPresent() ? "true" : "false") +
    ",\"data\":{\"peak_g\":" + String(max(peak, lastPeak), 3) +
    ",\"tilt_deg\":" + String(tiltDeg(), 1) +
    ",\"s_since_shake\":" + (shaken ? String((millis() - lastShake) / 1000) : String("null")) +
    ",\"soil_pct\":" + String(s) + "}";
}

void setup() {
  Wire.begin(21, 22);
  mpu.setupSensor();
  vib.setupSensor();
  soil.setup_analog_thresholds(SOIL_DRY, SOIL_WET);
  mpu.calibrate();
  delay(500);
  for (int i = 0; i < 200; i++) {   // keep still during boot
    float x, y, z;
    mpu.getAccel(x, y, z);
    bx += x / 200; by += y / 200; bz += z / 200;
    delay(5);
  }
  fx = bx; fy = by; fz = bz;
  net.begin(report);
}

void loop() {
  net.loop();
  if (mpuPresent()) {
    float x, y, z;
    mpu.getAccel(x, y, z);
    float dev = fabs(sqrt(x*x + y*y + z*z) - sqrt(bx*bx + by*by + bz*bz));
    peak = max(peak, dev);
    fx += 0.01 * (x - fx);
    fy += 0.01 * (y - fy); 
    fz += 0.01 * (z - fz);
    if (dev > SHAKE_G) { 
      shaken = true; 
      lastShake = millis(); 
    }
  }
  if (vib.isVibrating()) { 
    shaken = true; 
    lastShake = millis(); 
  }
  if (millis() - windowStart > 30000) {
    // peaks stay visible 30-60 s
    windowStart = millis();
    lastPeak = peak;
    peak = 0;
  }
  delay(10);
}
