# Setup

1. Copy the `my_lib` folder into `Arduino/libraries/`. Install the ESP32 board package and the `EspSoftwareSerial` library.
2. Edit Wi-Fi name, password and subnet in `my_lib/StationNet.h`. Edit PIN and phone numbers in `stations/alert/alert.ino`.
3. Flash each sketch in `stations/` to its own ESP32.

## Wiring (ESP32 GPIO)
| Station | Connections |
|---|---|
| landslide | MPU6050 SDA 21, SCL 22; SW-420 DO 27; YL-69 AO 35 |
| flood | Ultrasonic TRIG 5, ECHO 18 (through a divider) |
| rain | YL-83 AO 34 |
| alert | Siren relay 26; buzzer 25; button 27 to GND; SIM800L TXD to 16, RXD to 17 (divider) |

Power the SIM800L from its own ~4 V supply that can deliver 2 A, with a common ground.
Power sensor modules so that no ESP32 input gets more than 3.3 V.

## Interface for the central server
- `GET http://192.168.1.51/ping` (landslide), `.52` (flood), `.53` (rain), `.54` (alert).
  Returns `{"id","uptime_s","rssi","ok","data":{...}}`. Ping every 5 s; treat 3 misses as station lost.
- `GET http://192.168.1.54/advice?level=0|1|2&reason=text`. Send it every few seconds.
- The officer opens `http://192.168.1.54/` on a phone on the same network.
