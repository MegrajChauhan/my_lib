
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <LiquidCrystal_I2C.h>
#include <HardwareSerial.h>
#include <math.h>

// =================================================
// 1. WIFI CONFIGURATION
// =================================================

const char* WIFI_SSID = "MultiHazard-ESP32";
const char* WIFI_PASSWORD = "Hazard1234";

WebServer server(80);

// =================================================
// 2. PHONE NUMBER
// =================================================

const char* PHONE_NUMBER = "+97798XXXXXXXX";

// =================================================
// 3. PIN CONFIGURATION
// =================================================

#define TRIG_PIN       5
#define ECHO_PIN       18

#define DHT_PIN        4
#define DHT_TYPE       DHT11

#define RAIN_PIN       34
#define SOIL_PIN       35

#define VIBRATION_PIN  27
#define BUZZER_PIN     26

#define FLOAT_PIN      25
#define RELAY_PIN      32

#define GSM_RX         16
#define GSM_TX         17

// =================================================
// 4. MODULE CONFIGURATION
// =================================================

#define VIBRATION_ACTIVE_LOW true
#define FLOAT_ACTIVE_LOW true

#define RELAY_ACTIVE_LOW true

// Set true only if float switch is connected.
#define USE_FLOAT_SWITCH true

// Typical LCD address: 0x27.
// Some modules use 0x3F.
LiquidCrystal_I2C lcd(0x27, 16, 2);

DHT dht(DHT_PIN, DHT_TYPE);

Adafruit_MPU6050 mpu;

HardwareSerial gsm(2);

// =================================================
// 5. CALIBRATION
// =================================================

// Distance from ultrasonic sensor to tank bottom.
const float TANK_HEIGHT_CM = 200.0;

const float WATER_WARNING = 75.0;
const float WATER_CRITICAL = 90.0;

// Adjust after testing the rain sensor.
const int RAIN_THRESHOLD = 1800;

// Soil moisture calibration.
const int SOIL_DRY_VALUE = 3000;
const int SOIL_WET_VALUE = 1200;

// MPU6050 acceleration deviation threshold.
const float VIBRATION_THRESHOLD = 2.5;

// SMS cooldown.
const unsigned long SMS_COOLDOWN = 300000;

// =================================================
// 6. SENSOR VARIABLES
// =================================================

float temperature = NAN;
float humidity = NAN;

float distanceCm = NAN;
float waterLevelCm = NAN;
float waterPercent = NAN;

float accelerationDeviation = NAN;

int rainRaw = 0;
int soilRaw = 0;
int soilPercent = 0;

bool raining = false;
bool vibrationDetected = false;

bool mpuAvailable = false;
bool waterSensorAvailable = false;
bool dhtAvailable = false;

bool floodFloatTrigger = false;

bool pumpOn = false;

String waterStatus = "UNKNOWN";
String vibrationStatus = "UNKNOWN";
String soilStatus = "UNKNOWN";

unsigned long lastSensorRead = 0;
unsigned long lastDHTRead = 0;
unsigned long lastMPURead = 0;
unsigned long lastLCDUpdate = 0;

unsigned long lastSMSFlood = 0;
unsigned long lastSMSVibration = 0;
unsigned long lastSMSRain = 0;

// =================================================
// 7. OUTPUT CONTROL
// =================================================

void buzzerOn() {
  digitalWrite(BUZZER_PIN, HIGH);
}

void buzzerOff() {
  digitalWrite(BUZZER_PIN, LOW);
}

void pumpOnControl() {

  digitalWrite(
    RELAY_PIN,
    RELAY_ACTIVE_LOW ? LOW : HIGH
  );

  pumpOn = true;
}

void pumpOffControl() {

  digitalWrite(
    RELAY_PIN,
    RELAY_ACTIVE_LOW ? HIGH : LOW
  );

  pumpOn = false;
}

// =================================================
// 8. WATER LEVEL
// =================================================

float getDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {

    waterSensorAvailable = false;

    return NAN;
  }

  waterSensorAvailable = true;

  return duration * 0.0343 / 2.0;
}

void readWaterLevel() {

  distanceCm = getDistance();

  if (isnan(distanceCm)) {

    waterLevelCm = NAN;
    waterPercent = NAN;

    waterStatus = "SENSOR ERROR";

    return;
  }

  waterLevelCm =
    TANK_HEIGHT_CM - distanceCm;

  waterLevelCm = constrain(
    waterLevelCm,
    0,
    TANK_HEIGHT_CM
  );

  waterPercent =
    (waterLevelCm / TANK_HEIGHT_CM) * 100.0;

  if (floodFloatTrigger ||
      waterPercent >= WATER_CRITICAL) {

    waterStatus = "CRITICAL";

  }
  else if (waterPercent >= WATER_WARNING) {

    waterStatus = "WARNING";

  }
  else {

    waterStatus = "NORMAL";
  }
}

// =================================================
// 9. RAIN SENSOR
// =================================================

void readRainSensor() {

  rainRaw = analogRead(RAIN_PIN);

  // Typical YL-83:
  // Lower analog value often means wet.

  raining = rainRaw < RAIN_THRESHOLD;
}

// =================================================
// 10. SOIL MOISTURE
// =================================================

void readSoilSensor() {

  soilRaw = analogRead(SOIL_PIN);

  soilPercent = map(
    soilRaw,
    SOIL_DRY_VALUE,
    SOIL_WET_VALUE,
    0,
    100
  );

  soilPercent = constrain(
    soilPercent,
    0,
    100
  );

  if (soilPercent < 30) {

    soilStatus = "DRY";

  }
  else if (soilPercent < 70) {

    soilStatus = "NORMAL";

  }
  else {

    soilStatus = "WET";
  }
}

// =================================================
// 11. DHT11
// =================================================

void readDHT() {

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  dhtAvailable =
    !isnan(t) && !isnan(h);

  if (dhtAvailable) {

    temperature = t;
    humidity = h;
  }
  else {

    temperature = NAN;
    humidity = NAN;
  }
}

// =================================================
// 12. MPU6050 + SW420
// =================================================

void readMPU() {

  bool swTrigger =
    VIBRATION_ACTIVE_LOW
    ? digitalRead(VIBRATION_PIN) == LOW
    : digitalRead(VIBRATION_PIN) == HIGH;

  bool mpuTrigger = false;

  if (mpuAvailable) {

    sensors_event_t a, g, temp;

    mpu.getEvent(&a, &g, &temp);

    float magnitude = sqrt(
      a.acceleration.x * a.acceleration.x +
      a.acceleration.y * a.acceleration.y +
      a.acceleration.z * a.acceleration.z
    );

    accelerationDeviation =
      fabs(magnitude - 9.81);

    mpuTrigger =
      accelerationDeviation > VIBRATION_THRESHOLD;
  }

  vibrationDetected =
    swTrigger || mpuTrigger;

  vibrationStatus =
    vibrationDetected
    ? "UNUSUAL VIBRATION"
    : "STABLE";
}

// =================================================
// 13. FLOAT SWITCH
// =================================================

void readFloatSwitch() {

  if (!USE_FLOAT_SWITCH) {

    floodFloatTrigger = false;

    return;
  }

  int reading = digitalRead(FLOAT_PIN);

  floodFloatTrigger =
    FLOAT_ACTIVE_LOW
    ? reading == LOW
    : reading == HIGH;
}

// =================================================
// 14. GSM SMS FUNCTIONS
// =================================================

bool waitGSM(String expected,
             unsigned long timeout) {

  unsigned long start = millis();

  String response = "";

  while (millis() - start < timeout) {

    while (gsm.available()) {

      char c = gsm.read();

      response += c;

      Serial.write(c);
    }

    if (response.indexOf(expected) >= 0) {
      return true;
    }

    if (response.indexOf("ERROR") >= 0) {
      return false;
    }

    delay(10);
  }

  return false;
}

bool sendSMS(String message) {

  Serial.println("Preparing SMS...");

  while (gsm.available()) {
    gsm.read();
  }

  gsm.println("AT+CMGF=1");

  if (!waitGSM("OK", 3000)) {
    Serial.println("GSM text mode failed.");
    return false;
  }

  gsm.print("AT+CMGS=\"");
  gsm.print(PHONE_NUMBER);
  gsm.println("\"");

  if (!waitGSM(">", 5000)) {
    Serial.println("GSM SMS prompt failed.");
    return false;
  }

  gsm.print(message);

  gsm.write(26);

  if (waitGSM("+CMGS:", 20000)) {

    Serial.println("SMS sent.");

    return true;
  }

  Serial.println("SMS sending failed.");

  return false;
}

// =================================================
// 15. ALERT MANAGEMENT
// =================================================

void checkAlerts() {

  unsigned long now = millis();

  // FLOOD ALERT

  if (waterStatus == "CRITICAL" ||
      waterStatus == "WARNING") {

    if (lastSMSFlood == 0 ||
        now - lastSMSFlood >= SMS_COOLDOWN) {

      lastSMSFlood = now;

      String message =
        "FLOOD ALERT!\nWater: " +
        String(waterPercent, 1) +
        "%\nLevel: " +
        waterStatus;

      sendSMS(message);
    }
  }

  // VIBRATION ALERT

  if (vibrationDetected) {

    if (lastSMSVibration == 0 ||
        now - lastSMSVibration >= SMS_COOLDOWN) {

      lastSMSVibration = now;

      String message =
        "WARNING: UNUSUAL VIBRATION!\n"
        "Acceleration deviation: " +
        String(accelerationDeviation, 2) +
        " m/s2.\nVerify the event.";

      sendSMS(message);
    }
  }

  // RAIN ALERT

  if (raining) {

    if (lastSMSRain == 0 ||
        now - lastSMSRain >= SMS_COOLDOWN) {

      lastSMSRain = now;

      String message =
        "RAIN DETECTED!\n"
        "Analog reading: " +
        String(rainRaw);

      sendSMS(message);
    }
  }

  // LOCAL BUZZER

  if (waterStatus == "CRITICAL" ||
      vibrationDetected) {

    buzzerOn();

  }
  else {

    buzzerOff();
  }
}

// =================================================
// 16. LCD DISPLAY
// =================================================

void updateLCD() {

  lcd.clear();

  lcd.setCursor(0, 0);

  if (waterStatus == "SENSOR ERROR") {

    lcd.print("WATER SENSOR ERR");

  }
  else {

    lcd.print("Water:");

    if (isnan(waterPercent)) {
      lcd.print("--");
    }
    else {
      lcd.print(waterPercent, 0);
      lcd.print("% ");
    }

    lcd.print(waterStatus.substring(0, 6));
  }

  lcd.setCursor(0, 1);

  if (dhtAvailable) {

    lcd.print("T:");
    lcd.print(temperature, 0);

    lcd.print("C H:");
    lcd.print(humidity, 0);

    lcd.print("%");

  }
  else {

    lcd.print("DHT SENSOR ERROR");
  }
}

// =================================================
// 17. JSON HELPERS
// =================================================

String jsonNumber(float value, int decimals = 1) {

  if (isnan(value)) {
    return "null";
  }

  return String(value, decimals);
}

// =================================================
// 18. DASHBOARD HTML
// =================================================

const char webpage[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>Multi-Hazard Monitoring</title>

<style>

* {
  box-sizing:border-box;
}

body {
  background:#101827;
  color:white;
  font-family:Arial,sans-serif;
  margin:0;
  padding:15px;
}

header {
  text-align:center;
  padding:15px;
}

h1 {
  color:#38bdf8;
  font-size:25px;
}

.subtitle {
  color:#94a3b8;
}

.grid {
  display:grid;
  grid-template-columns:repeat(auto-fit,minmax(155px,1fr));
  gap:13px;
}

.card {
  background:#1e293b;
  padding:18px;
  border-radius:13px;
  border:1px solid #334155;
}

.card h3 {
  color:#cbd5e1;
  font-size:15px;
}

.value {
  font-size:23px;
  font-weight:bold;
  margin:12px 0;
  color:#38bdf8;
  overflow-wrap:anywhere;
}

.normal {
  color:#22c55e;
}

.warning {
  color:#facc15;
}

.critical {
  color:#ef4444;
}

.controls {
  background:#1e293b;
  padding:20px;
  margin-top:18px;
  border-radius:13px;
}

button {
  padding:13px 22px;
  border:0;
  border-radius:8px;
  color:white;
  font-weight:bold;
  cursor:pointer;
  margin:5px;
}

.on {
  background:#16a34a;
}

.off {
  background:#dc2626;
}

small {
  color:#94a3b8;
}

</style>

</head>

<body>

<header>

<h1>Multi-Hazard Monitoring System</h1>

<p class="subtitle">
ESP32 LIVE DISASTER MONITORING
</p>

<p id="connection">Connecting...</p>

</header>

<div class="grid">

<div class="card">
<h3>Water Level</h3>
<div class="value" id="water">--</div>
<p id="waterStatus">--</p>
<small>Ultrasonic sensor</small>
</div>

<div class="card">
<h3>Rain Detection</h3>
<div class="value" id="rain">--</div>
<small id="rainRaw">--</small>
</div>

<div class="card">
<h3>Soil Moisture</h3>
<div class="value" id="soil">--</div>
<p id="soilStatus">--</p>
</div>

<div class="card">
<h3>Temperature</h3>
<div class="value" id="temp">--</div>
</div>

<div class="card">
<h3>Humidity</h3>
<div class="value" id="humidity">--</div>
</div>

<div class="card">
<h3>Ground Vibration</h3>
<div class="value" id="vibration">--</div>
<small id="deviation">--</small>
</div>

<div class="card">
<h3>Water Sensor</h3>
<div class="value" id="waterSensor">--</div>
</div>

<div class="card">
<h3>MPU6050</h3>
<div class="value" id="mpu">--</div>
</div>

<div class="card">
<h3>DHT11</h3>
<div class="value" id="dht">--</div>
</div>

<div class="card">
<h3>Float Switch</h3>
<div class="value" id="float">--</div>
</div>

<div class="card">
<h3>Water Pump</h3>
<div class="value" id="pump">--</div>
</div>

</div>

<div class="controls">

<h3>Water Pump Control</h3>

<p>Manual control of the pump relay.</p>

<button class="on" onclick="pumpControl('on')">
PUMP ON
</button>

<button class="off" onclick="pumpControl('off')">
PUMP OFF
</button>

<p id="pumpMessage">Waiting...</p>

</div>

<div class="controls">

<h3>System Information</h3>

<p>Wi-Fi: ESP32 Access Point</p>

<p>IP: 192.168.4.1</p>

<p>Update interval: 2 seconds</p>

<p>Last update: <span id="updated">--</span></p>

</div>

<script>

function setStatus(id, value, level) {

  const element = document.getElementById(id);

  element.innerText = value;

  element.className = "value " + level;
}

async function updateData() {

  try {

    const response = await fetch('/api/data');

    if (!response.ok) throw new Error("HTTP error");

    const d = await response.json();

    document.getElementById('connection').innerText =
      "● SYSTEM ONLINE";

    document.getElementById('connection').className =
      "normal";

    document.getElementById('water').innerText =
      d.waterPercent === null
      ? "N/A"
      : d.waterPercent + "% (" + d.waterLevel + " cm)";

    setStatus(
      'waterStatus',
      d.waterStatus,
      d.waterStatus === 'CRITICAL' ? 'critical' :
      d.waterStatus === 'WARNING' ? 'warning' : 'normal'
    );

    setStatus(
      'rain',
      d.raining ? 'RAIN DETECTED' : 'NO RAIN',
      d.raining ? 'warning' : 'normal'
    );

    document.getElementById('rainRaw').innerText =
      'Analog: ' + d.rainRaw;

    document.getElementById('soil').innerText =
      d.soil + '%';

    document.getElementById('soilStatus').innerText =
      d.soilStatus;

    document.getElementById('temp').innerText =
      d.temperature === null ? 'N/A' : d.temperature + ' °C';

    document.getElementById('humidity').innerText =
      d.humidity === null ? 'N/A' : d.humidity + ' %';

    setStatus(
      'vibration',
      d.vibrationStatus,
      d.vibration ? 'warning' : 'normal'
    );

    document.getElementById('deviation').innerText =
      'Acceleration deviation: ' + d.deviation + ' m/s²';

    setStatus(
      'waterSensor',
      d.waterSensorAvailable ? 'ONLINE' : 'FAULT',
      d.waterSensorAvailable ? 'normal' : 'critical'
    );

    setStatus(
      'mpu',
      d.mpuAvailable ? 'ONLINE' : 'FAULT',
      d.mpuAvailable ? 'normal' : 'critical'
    );

    setStatus(
      'dht',
      d.dhtAvailable ? 'ONLINE' : 'FAULT',
      d.dhtAvailable ? 'normal' : 'critical'
    );

    setStatus(
      'float',
      d.floatTrigger ? 'HIGH WATER' : 'NORMAL',
      d.floatTrigger ? 'critical' : 'normal'
    );

    setStatus(
      'pump',
      d.pumpOn ? 'RUNNING' : 'OFF',
      d.pumpOn ? 'warning' : 'normal'
    );

    document.getElementById('updated').innerText =
      new Date().toLocaleTimeString();

  }
  catch(error) {

    document.getElementById('connection').innerText =
      "● CONNECTION LOST";

    document.getElementById('connection').className =
      "critical";

  }

}

async function pumpControl(state) {

  try {

    const response = await fetch('/pump?state=' + state);

    const result = await response.text();

    document.getElementById('pumpMessage').innerText =
      result;

    updateData();

  }
  catch(error) {

    document.getElementById('pumpMessage').innerText =
      "Pump command failed";

  }

}

setInterval(updateData, 2000);

updateData();

</script>

</body>

</html>

)rawliteral";

// =================================================
// 19. WEB SERVER ROUTES
// =================================================

void handleRoot() {

  server.send_P(
    200,
    "text/html",
    webpage
  );
}

void handleData() {

  String json = "{";

  json += "\"temperature\":" +
          jsonNumber(temperature) + ",";

  json += "\"humidity\":" +
          jsonNumber(humidity) + ",";

  json += "\"waterLevel\":" +
          jsonNumber(waterLevelCm) + ",";

  json += "\"waterPercent\":" +
          jsonNumber(waterPercent) + ",";

  json += "\"waterStatus\":\"" +
          waterStatus + "\",";

  json += "\"rainRaw\":" +
          String(rainRaw) + ",";

  json += "\"raining\":" +
          String(raining ? "true" : "false") + ",";

  json += "\"soil\":" +
          String(soilPercent) + ",";

  json += "\"soilRaw\":" +
          String(soilRaw) + ",";

  json += "\"soilStatus\":\"" +
          soilStatus + "\",";

  json += "\"deviation\":" +
          jsonNumber(accelerationDeviation, 2) + ",";

  json += "\"vibration\":" +
          String(vibrationDetected ? "true" : "false") + ",";

  json += "\"vibrationStatus\":\"" +
          vibrationStatus + "\",";

  json += "\"waterSensorAvailable\":" +
          String(waterSensorAvailable ? "true" : "false") + ",";

  json += "\"mpuAvailable\":" +
          String(mpuAvailable ? "true" : "false") + ",";

  json += "\"dhtAvailable\":" +
          String(dhtAvailable ? "true" : "false") + ",";

  json += "\"floatTrigger\":" +
          String(floodFloatTrigger ? "true" : "false") + ",";

  json += "\"pumpOn\":" +
          String(pumpOn ? "true" : "false");

  json += "}";

  server.send(
    200,
    "application/json",
    json
  );
}

void handlePump() {

  if (!server.hasArg("state")) {

    server.send(400, "text/plain", "Missing state");

    return;
  }

  String state = server.arg("state");

  if (state == "on") {

    pumpOnControl();

    server.send(200, "text/plain", "Pump turned ON");

  }
  else if (state == "off") {

    pumpOffControl();

    server.send(200, "text/plain", "Pump turned OFF");

  }
  else {

    server.send(400, "text/plain", "Invalid command");
  }
}

// =================================================
// 20. SETUP
// =================================================

void setup() {

  Serial.begin(115200);

  // Outputs are set to safe OFF states before
  // enabling their output modes.

  digitalWrite(BUZZER_PIN, LOW);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(
    RELAY_PIN,
    RELAY_ACTIVE_LOW ? HIGH : LOW
  );

  pinMode(RELAY_PIN, OUTPUT);

  pumpOn = false;

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(VIBRATION_PIN, INPUT);

  if (USE_FLOAT_SWITCH) {
    pinMode(FLOAT_PIN, INPUT_PULLUP);
  }

  analogReadResolution(12);

  analogSetPinAttenuation(RAIN_PIN, ADC_11db);
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);

  dht.begin();

  Wire.begin(21, 22);

  // LCD

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("MULTI HAZARD");
  lcd.setCursor(0, 1);
  lcd.print("INITIALIZING...");

  // MPU6050

  mpuAvailable = mpu.begin();

  if (mpuAvailable) {

    mpu.setAccelerometerRange(
      MPU6050_RANGE_8_G
    );

    mpu.setGyroRange(
      MPU6050_RANGE_500_DEG
    );

    mpu.setFilterBandwidth(
      MPU6050_BAND_21_HZ
    );

    Serial.println("MPU6050 connected.");

  }
  else {

    Serial.println("MPU6050 not detected.");
  }

  // GSM

  gsm.begin(
    9600,
    SERIAL_8N1,
    GSM_RX,
    GSM_TX
  );

  delay(2000);

  gsm.println("AT");
  delay(500);

  gsm.println("ATE0");
  delay(500);

  gsm.println("AT+CMGF=1");
  delay(500);

  Serial.println("GSM UART initialized.");

  // WIFI ACCESS POINT

  WiFi.mode(WIFI_AP);

  bool wifiStarted =
    WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);

  if (wifiStarted) {

    Serial.println("WiFi AP started.");

    Serial.print("Dashboard: http://");

    Serial.println(WiFi.softAPIP());

  }
  else {

    Serial.println("WiFi AP failed.");
  }

  // WEB ROUTES

  server.on("/", handleRoot);

  server.on("/api/data", handleData);

  server.on("/pump", handlePump);

  server.begin();

  Serial.println("Web server started.");

  delay(1000);

  lcd.clear();

  Serial.println("System ready.");
}

// =================================================
// 21. MAIN LOOP
// =================================================

void loop() {

  server.handleClient();

  unsigned long now = millis();

  // Sensor readings every second.

  if (now - lastSensorRead >= 1000) {

    lastSensorRead = now;

    readFloatSwitch();

    readWaterLevel();

    readRainSensor();

    readSoilSensor();
  }

  // DHT11 reading every 2 seconds.

  if (now - lastDHTRead >= 2000) {

    lastDHTRead = now;

    readDHT();
  }

  // MPU6050 and SW-420 every 250ms.

  if (now - lastMPURead >= 250) {

    lastMPURead = now;

    readMPU();
  }

  // LCD update every 2 seconds.

  if (now - lastLCDUpdate >= 2000) {

    lastLCDUpdate = now;

    updateLCD();
  }

  // Emergency alerts.

  checkAlerts();

  delay(5);
}
