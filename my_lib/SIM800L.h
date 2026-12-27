#ifndef _SIM800L_
#define _SIM800L_

#include <Arduino.h>
#include <SoftwareSerial.h>
#include <core.h>

// This shit is complicated though.
// I just took a lot of the code and pasted it here.
// Needs ACTUAL testing

/*
 * The SIM800L GSM module. It is controlled with "AT commands" (text commands sent over serial).
 *
 * Things from the reference:
 * - It is 2G ONLY. It stops working wherever the operator turns 2G off.
 * - Power: 3.4V to 4.4V, with bursts up to 2A. NEVER power it from the board's 5V or 3.3V pin.
 *   Use a Li-ion cell or a buck converter set to about 4V, and share GND.
 * - Its RXD pin is not 5V safe: use a voltage divider (two resistors) from the board's TX.
 * - Attach the antenna and use an unlocked SIM (no PIN).
 * */

// named from the board's side: RX connects to the module's TXD, TX to its RXD
#define DEFAULT_GSM_RX_PIN 2
#define DEFAULT_GSM_TX_PIN 3

namespace my_lib {
  class SIM800L {
    SoftwareSerial gsm;

    // read until `expected` shows up; false on ERROR or timeout
    bool waitFor(const char* expected, unsigned long timeout_ms) {
      String response;
      unsigned long start = millis();
      while (millis() - start < timeout_ms) {
        while (gsm.available()) {
          response += (char)gsm.read();
          if (response.indexOf(expected) >= 0) return true;
          if (response.indexOf("ERROR") >= 0) return false;
          if (response.length() > 64) response.remove(0, 32);
        }
      }
      return false;
    }

    bool command(const char* cmd, const char* expected = "OK", unsigned long timeout_ms = 2000) {
      while (gsm.available()) gsm.read(); // drop old data
      gsm.println(cmd);
      return waitFor(expected, timeout_ms);
    }

    public:

    SIM800L(uint8_t rx = DEFAULT_GSM_RX_PIN, uint8_t tx = DEFAULT_GSM_TX_PIN): gsm(rx, tx) {}

    // returns false if the module does not answer
    bool setupModule(long baud = 9600) {
      gsm.begin(baud);
      delay(1000);
      for (uint8_t i = 0; i < 5; i++) {
        if (command("AT")) {
          command("ATE0");             // no echo
          return command("AT+CMGF=1"); // SMS in text mode
        }
        delay(500);
      }
      CORE_PRINTLN("SIM800L: no response");
      return false;
    }

    bool isRegistered() {
      // ",1" is home network, ",5" is roaming
      if (command("AT+CREG?", ",1")) return true;
      return command("AT+CREG?", ",5");
    }

    bool sendSMS(const char* number, const char* text) {
      while (gsm.available()) gsm.read();
      gsm.print("AT+CMGS=\"");
      gsm.print(number);
      gsm.println("\"");
      if (!waitFor(">", 5000)) return false;
      gsm.print(text);
      gsm.write(26); // 26 means Ctrl+Z means "send"
      return waitFor("OK", 60000);
    }

    bool call(const char* number) {
      while (gsm.available()) gsm.read();
      gsm.print("ATD");
      gsm.print(number);
      gsm.println(";");
      return waitFor("OK", 10000);
    }

    bool hangUp() { return command("ATH"); }
  };
};

#endif
