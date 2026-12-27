#ifndef _WATER_PUMP_
#define _WATER_PUMP_

#include <Arduino.h>
#include <Relay.h>

/*
 * Water Pumps!
 * Never power a pump from a board pin (unless u are an idiot).
 * Switch it with a relay and give it its own supply.
 * Do not run these pumps dry, they overheat and die (or cool them =]).
 * */

namespace my_lib {
  class WaterPump: public Relay {
    public:

    using Relay::Relay;

    void setupPump() { setupRelay(); }

    // run for a fixed time, then stop
    void pumpFor(unsigned long duration_ms) {
      on();
      delay(duration_ms);
      off();
    }
  };
};

#endif
