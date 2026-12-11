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
  initSerial();
  settings.load();
  effectSettings.load();
  easterEgg.load();
  wifiExtra.load();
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
