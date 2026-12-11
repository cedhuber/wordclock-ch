#include <Arduino.h>
#include "Settings.h"
#include "ClockSettings.h"
#include "ClockDisplayHAL.h"
#include "NetworkManager.h"
#include "SerialHelper.h"
#include "GifPlayer.h"
#include "WordClock.h"
#include "WebPortal.h"
#include "Effects.h"

NetworkManager networkManager(TIMEZONE, NTP_SERVER);
ClockDisplayHAL clockDisplayHAL(LED_PIN, 255);
GifPlayer gifPlayer(&clockDisplayHAL);
fx::Effects effects;
WordClock wordClock(&clockDisplayHAL, &networkManager, &gifPlayer, &effects);
WebPortal webPortal(&networkManager, &wordClock, &effects);

void setup()
{
  // switch off the on-board LED of the NodeMCU (GPIO16 / D0, active low).
  // The blue LED on the ESP-12 module sits on GPIO2 / D4, our LED data pin, so it is left alone.
  pinMode(16, OUTPUT);
  digitalWrite(16, HIGH);
  initSerial();
  settings.load();
  effectSettings.load();
  easterEgg.load();
  effects.setText(effectSettings.scrollText);
  clockDisplayHAL.setup();
  networkManager.setup();
  webPortal.setup();
  wordClock.setup();
}

void loop()
{
  networkManager.update();
  webPortal.update();
  wordClock.displayTime();
  delay(5);
}
