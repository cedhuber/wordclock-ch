#include <Arduino.h>
#include "Settings.h"
#include "ClockSettings.h"
#include "ClockDisplayHAL.h"
#include "NetworkManager.h"
#include "SerialHelper.h"
#include "GifPlayer.h"
#include "WordClock.h"
#include "WebPortal.h"

NetworkManager networkManager(TIMEZONE, NTP_SERVER);
ClockDisplayHAL clockDisplayHAL(LED_PIN, 255);
GifPlayer gifPlayer(&clockDisplayHAL);
WordClock wordClock(&clockDisplayHAL, &networkManager, &gifPlayer);
WebPortal webPortal(&networkManager, &wordClock);

void setup()
{
  initSerial();
  settings.load();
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
  delay(20);
}
