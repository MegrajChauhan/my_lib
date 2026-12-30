#ifndef _HC_SR04_
#define _HC_SR04_

// The generic Ultrasonic sensor found in Nepal.
// It transmits ultrasonic waves and detects the reflection. Does it use modulated signals or not? Will anything producing ultrasonic 
// sound waves confuse it? The answers are unknown. It's accuracy is questionable after a certain distance.
// As the wave propagates, it does so as a cone whole volume gradually increases.
// It is not recommended to use this sensor for accurate object detection.
// It shall be used to probe approximate distance of the closest object within its cone. 

#define DEFAULT_ECHO_PIN 10
#define DEFAULT_TRIG_PIN 9

namespace my_lib {
  class HCSR04 {
    uint8_t trig_pin = DEFAULT_TRIG_PIN;
    uint8_t echo_pin = DEFAULT_ECHO_PIN;

    public:

    HCSR04() = default;

    HCSR04(uint8_t trig, uint8_t echo): trig_pin(trig), echo_pin(echo) {}

    void setupSensor() {
      pinMode(echo_pin, INPUT);
      pinMode(trig_pin, OUTPUT);
    }

    // Using this is not safe as HCSR04 returns 0 when it timesout
    float getDistanceInCm() {
      digitalWrite(trig_pin, HIGH);
      delayMicroseconds(10);
      digitalWrite(trig_pin, LOW);

      float duration = pulseIn(echo_pin, HIGH);
      return (0.017 * duration);
    }

    // A much better choice. It takes multiple readings and provides a median
    // 'N' is the number of readings to take.
    // A return of -1 implies that the sensor isn't responding properly.
    float getDistanceInCmMedian(uint8_t N = 5) {
      float readings[N];
      uint8_t n = 0;
      for (int i = 0; i < N; i++) {
        float v = getDistanceInCm();
        if (v >= 2 && v <= 200) {
          // The range can be changed easily but the accuracy of this sensor with increasing distance is bad.
          // This is a gracious range
          uint8_t T = n++;
          while (T && readings[T - 1] > v) {
            readings[T] = readings[T-1];
            T--;
          }
          readings[T] = v;
        }
      }
      return (n >= 3)? readings[n/2]:-1;
    }
  };
};

#endif
