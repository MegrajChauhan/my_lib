#ifndef _STATION_NET_
#define _STATION_NET_

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

#define NET_SSID "Name"
#define NET_PASS "Password"
#define NET_PREFIX 192, 168, 1   // stations get 192.168.1.<host>

namespace my_lib {
  // Wi-Fi plus GET /ping, which is both the heartbeat and the data feed
  class StationNet {
    const char* id;
    uint8_t host;
    String (*report)() = nullptr;
    unsigned long lastTry = 0;

    void connect() {
      lastTry = millis();
      WiFi.disconnect();
      WiFi.begin(NET_SSID, NET_PASS);
    }

  public:
    WebServer server{80};
    unsigned long lastPing = 0;  // 0 = never pinged

    StationNet(const char* _id, uint8_t _host): id(_id), host(_host) {}

    // report() returns: "ok":true,"data":{...}
    void begin(String (*_report)()) {
      report = _report;
      WiFi.mode(WIFI_STA);
      IPAddress ip(NET_PREFIX, host), gateway(NET_PREFIX, 1), mask(255, 255, 255, 0);
      WiFi.config(ip, gateway, mask);
      connect();
      server.on("/ping", [this]() {
        lastPing = millis();
        server.send(200, "application/json", String("{\"id\":\"") + id +
          "\",\"uptime_s\":" + String(millis() / 1000) +
          ",\"rssi\":" + String(WiFi.RSSI()) + "," + report() + "}");
      });
      server.begin();
    }

    void loop() {
      if (WiFi.status() != WL_CONNECTED && millis() - lastTry > 10000) connect();
      server.handleClient();
    }
  };
};

#endif
