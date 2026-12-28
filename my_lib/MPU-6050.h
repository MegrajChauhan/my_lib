#ifndef _MPU_6050_
#define _MPU_6050_

#include <Wire.h>

/*
 * The pins on an MPU6050 that are of interest to us are: SCL, SDA, and ADO.
 * The interrupt, INT, pin is of no interest to us and so are the auxillary pins.
 * For our simple use cases, ADO should be either grounded or set to HIGH through some pin at all times.
 * If ADO is grounded, the address of the accelerometer is 0x68 else it is 0x69. These are the 
 * I2C bus addresses. Thus, there can only be 2 MPU6050 connected at anytime. The pins for 
 * SCL and SDA across different boards is mentioned in LCD-I2C.h module.
 * */

#define MPU_6050_ADDR_LOW 0x68
#define MPU_6050_ADDR_HIGH 0x69

namespace my_lib {
  class MPU6050 {
    uint8_t addr = MPU_6050_ADDR_LOW;
    uint16_t accelConvFactor = 16384;
    uint16_t gyroConvFactor = 131;

    // Calibrated offsets to reduce error
    float aXoff = 0, aYoff = 0, aZoff = 0;
    float waXoff = 0, waYoff = 0, waZoff = 0;

    public:

      MPU6050(uint8_t _addr = MPU_6050_ADDR_LOW): addr(_addr) {}

      // All of the registers of the sensor
      enum mpuRegister_t: byte {
        ACCEL_X_HIGH = 0x3B,
        ACCEL_X_LOW = 0x3C,
        ACCEL_Y_HIGH = 0x3D,
        ACCEL_Y_LOW = 0x3E,
        ACCEL_Z_HIGH = 0x3F,
        ACCEL_Z_LOW = 0x40,
        TEMPR_HIGH = 0x41,
        TEMPR_LOW = 0x42,
        GYRO_X_HIGH = 0x43,
        GYRO_X_LOW = 0x44,
        GYRO_Y_HIGH = 0x45,
        GYRO_Y_LOW = 0x46,
        GYRO_Z_HIGH = 0x47,
        GYRO_Z_LOW = 0x48,
        SAMPLE_RATE_DIV = 0x19,
        CONFIG = 0x1A,
        ACCEL_CONFIG = 0x1C,
        GYRO_CONFIG = 0x1B,
        PWR_MGMT = 0x6B,
      };

      /*
       * Wire.begin() must be called before this call 
       * */
      void setupSensor() {
        writeRegister(PWR_MGMT, 0x01); // wakeup the sensor
        writeRegister(SAMPLE_RATE_DIV, 0x05); // sets the sampling rate to 125Hz (1kHz/(7+1))
        writeRegister(CONFIG, 0x03);    // enable the low pass filter at 44Hz for noise reduction
        writeRegister(GYRO_CONFIG, 0x00); // set gyroscope range to +- 250 deg/s 
        writeRegister(ACCEL_CONFIG, 0x00); // set accelerometer range to +- 2g
      }

      /*
       * Get the acceleration along X-axis
       * */
      float getAccelX() {
        probeSensor(ACCEL_X_HIGH, 2);
        return ((readWord() - aXoff)/accelConvFactor);
      }

      /*
       * Get the acceleration along Y-axis
       * */
      float getAccelY() {
        probeSensor(ACCEL_Y_HIGH, 2);
        return ((readWord() - aYoff)/accelConvFactor);
      }

      /*
       * Get the acceleration along Z-axis
       * */
      float getAccelZ() {
        probeSensor(ACCEL_Z_HIGH, 2);
        return ((readWord() - aZoff)/accelConvFactor);
      }
      
      /*
       * Get the angular acceleration along X-axis
       * */
      float getWAccelX() {
        probeSensor(GYRO_X_HIGH, 2);
        return ((readWord() - waXoff)/gyroConvFactor);
      }

      /*
       * Get the angular acceleration along Y-axis
       * */
      float getWAccelY() {
        probeSensor(GYRO_Y_HIGH, 2);
        return ((readWord() - waYoff)/gyroConvFactor);
      }

      /*
       * Get the angular acceleration along Z-axis
       * */
      float getWAccelZ() {
        probeSensor(GYRO_Z_HIGH, 2);
        return ((readWord() - waZoff)/gyroConvFactor);
      }

      // get acceleration across all three directions
      void getAccel(float &x, float &y, float &z) {
        probeSensor(ACCEL_X_HIGH, 6);
        x = (readWord() - aXoff)/accelConvFactor;
        y = (readWord() - aYoff)/accelConvFactor;
        z = (readWord() - aZoff)/accelConvFactor;
      }

      // get angular acceleration across all three directions
      void getWAccel(float &x, float &y, float &z) {
        probeSensor(GYRO_X_HIGH, 6);
        x = (readWord() - waXoff)/gyroConvFactor;
        y = (readWord() - waYoff)/gyroConvFactor;
        z = (readWord() - waZoff)/gyroConvFactor;
      }

      /*
       * Calibrate the sensor. The sensor has some errors from manufacturing process itself.
       * This will calibrate the sensor and get the estimated errors.
       * */
      void calibrate(uint16_t samples = 500) {
        CORE_PRINTLN("MPU6050 calibration beginning (keep the sensor flat on a stable surface and don't move!)");
        int16_t aX = 0, aY = 0, aZ = 0;
        int16_t waX = 0, waY = 0, waZ = 0;

        for (int i = 0; i < samples; i++) {
          probeSensor(ACCEL_X_HIGH, 14);
          aX += readWord();
          aY += readWord();
          aZ += readWord();
          readWord(); // for the tempr, no need
          waX += readWord();
          waY += readWord();
          waZ += readWord();
        }

        aXoff = aX/samples;
        aYoff = aY/samples;
        aZoff = aZ/samples;

        waXoff = waX/samples;
        waYoff = waY/samples;
        waZoff = waZ/samples;

        CORE_PRINT("Offset AccelX = "); CORE_PRINTLN(aXoff);
        CORE_PRINT("Offset AccelY = "); CORE_PRINTLN(aYoff);
        CORE_PRINT("Offset AccelZ = "); CORE_PRINTLN(aZoff);
        CORE_PRINT("Offset GyroX = "); CORE_PRINTLN(waXoff);
        CORE_PRINT("Offset GyroY = "); CORE_PRINTLN(waYoff);
        CORE_PRINT("Offset GyroZ = "); CORE_PRINTLN(waZoff);
      }

    private:
      void writeRegister(mpuRegister_t reg, byte value) {
        Wire.beginTransmission(addr);
        Wire.write(reg);
        Wire.write(value);
        Wire.endTransmission(true);
      }

      int16_t readWord() {
        int16_t high = Wire.read();
        int16_t low = Wire.read();
        return (high << 8) | low;
      }

      void probeSensor(mpuRegister_t reg, uint8_t len) {
        Wire.beginTransmission(addr);
        Wire.write(reg);
        Wire.endTransmission(false);
        Wire.requestFrom(addr, len, true);
      }
  };
};

#endif
