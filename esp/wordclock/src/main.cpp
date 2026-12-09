#include <Arduino.h>
#include "Settings.h"
#include "ClockDisplayHAL.h"
#include "NetworkManager.h"
#include "SerialHelper.h"
#include "GifPlayer.h"
#include "WordClock.h"

NetworkManager networkManager(WIFI_SSID, WIFI_PASSWORD, TIMEZONE, NTP_SERVER);
ClockDisplayHAL clockDisplayHAL(LED_PIN, LED_BRIGHTNESS);
GifPlayer gifPlayer(&clockDisplayHAL);
WordClock wordClock(&clockDisplayHAL, &networkManager, &gifPlayer);

void setup()
{
  initSerial();
  clockDisplayHAL.setup();
  networkManager.setup();
  wordClock.setup();
}

void loop()
{
  networkManager.update();
  wordClock.displayTime();
  delay(1000);
}
