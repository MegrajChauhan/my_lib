#include <SoftwareSerial.h>  // install "EspSoftwareSerial"
#include <core.h>
#include <Buzzer.h>
#include <Switch.h>
#include <SIM800L.h>
#include <StationNet.h>

const char* PIN_CODE = "4821";  // CHANGE THIS
const char* NUMBERS[] = {"+97798XXXXXXXX"};
const char* SMS_TEXT = "EMERGENCY: Evacuate now. Move to high ground, away from the river and slopes.";

my_lib::Siren siren(26);         // relay, active LOW
my_lib::Buzzer buzzer(25);       // small buzzer to get the officer's attention
my_lib::Switch button(27);       // physical siren on/off
my_lib::SIM800L gsm(16, 17);
my_lib::StationNet net("alert", 54);

int level = 0;                   // 0 normal, 1 watch, 2 danger
String reason = "none", smsStatus = "idle";
volatile bool smsWanted = false, gsmOk = false;
unsigned long sirenStart = 0, lastBeep = 0;

void setSiren(bool on) {
  if (on) { 
    siren.on(); 
    sirenStart = millis(); 
  } else 
    siren.off();
}

bool centralOnline() {
  return net.lastPing && millis() - net.lastPing < 30000;
}

// runs separately so a slow SMS never stops /ping or the siren controls
void smsTask(void*) {
  gsmOk = gsm.setupModule();
  for (;;) {
    if (smsWanted) {
      int sent = 0, total = sizeof(NUMBERS) / sizeof(NUMBERS[0]);
      smsStatus = "sending";
      for (int i = 0; i < total; i++)
        if (gsm.sendSMS(NUMBERS[i], SMS_TEXT)) sent++;
      gsmOk = sent > 0;
      smsStatus = "sent " + String(sent) + "/" + String(total);
      smsWanted = false;
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

String report() {
  return String("\"ok\":") + (gsmOk ? "true" : "false") +
    ",\"data\":{\"siren\":" + (siren.isOn() ? "true" : "false") +
    ",\"sms\":\"" + smsStatus + "\",\"level\":" + String(level) + "}";
}

void page() {
  const char* names[] = {"NORMAL", "WATCH", "DANGER"};
  String h = "<meta name=viewport content='width=device-width'>"
    "<body style='font-family:sans-serif;padding:16px'><h2>Village alert</h2>";
  h += String("<p>Level: <b>") + names[level] + "</b><br>Reason: " + reason +
       "<br>Central: " + (centralOnline() ? "online" : "<b>OFFLINE</b>") +
       "<br>Siren: " + (siren.isOn() ? "ON" : "off") +
       "<br>GSM: " + (gsmOk ? "ok" : "problem") + "<br>SMS: " + smsStatus + "</p>";
  h += "<form method=post action=/act><input name=pin type=password placeholder=PIN><p>"
       "<button name=do value=on>Siren ON</button> "
       "<button name=do value=off>Siren OFF</button> "
       "<button name=do value=sms>Send evacuation SMS</button></form>"
       "<p><a href=/>Refresh</a>";
  net.server.send(200, "text/html", h);
}

void act() {
  if (net.server.arg("pin") != PIN_CODE) {
    net.server.send(403, "text/plain", "Wrong PIN");
    return;
  }
  String d = net.server.arg("do");
  if (d == "on") setSiren(true);
  else if (d == "off") setSiren(false);
  else if (d == "sms" && !smsWanted) smsWanted = true;
  net.server.sendHeader("Location", "/");
  net.server.send(303);
}

// central -> alert: /advice?level=0..2&reason=text  (advises only, never sounds the siren)
void advice() {
  if (!net.server.hasArg("level")) {
    net.server.send(400, "text/plain", "missing level");
    return;
  }
  level = constrain(net.server.arg("level").toInt(), 0, 2);
  reason = net.server.arg("reason").substring(0, 80);
  reason.replace("<", "");
  net.lastPing = millis();
  net.server.send(200, "text/plain", "ok");
}

void setup() {
  siren.setupRelay();
  buzzer.setupBuzzer();
  button.setupSwitch();
  net.server.on("/", page);
  net.server.on("/act", HTTP_POST, act);
  net.server.on("/advice", advice);
  net.begin(report);
  xTaskCreate(smsTask, "sms", 4096, nullptr, 1, nullptr);
}

void loop() {
  net.loop();
  if (button.pressed()) setSiren(!siren.isOn());
  if (siren.isOn() && millis() - sirenStart > 120000) siren.off();  // auto stop

  // fast beeps = danger, slow beeps = watch or central lost
  bool lost = millis() > 60000 && !centralOnline();
  unsigned long gap = level == 2 ? 1000 : (level == 1 || lost) ? 10000 : 0;
  if (gap && millis() - lastBeep > gap) {
    lastBeep = millis();
    buzzer.beep(1, 80);
  }
}
