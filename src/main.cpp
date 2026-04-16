#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>

#include "aidoser.h"

AIDoser doser("AIDoser-Setup");

void setup() {
  Serial.begin(115200);
  delay(300);

  WiFi.persistent(false);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  esp_wifi_set_ps(WIFI_PS_NONE);

  configTime(-6 * 3600, 3600, "pool.ntp.org");

  doser.begin();
  doser.startNetwork();
}

void loop() {
  doser.tick();
}
