#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H

#include <Arduino.h>
#if defined(ESP8266)
#include <ESP8266WebServer.h>
typedef ESP8266WebServer WebServerType;
#else
#include <WebServer.h>
typedef WebServer WebServerType;
#endif
#include "NetworkManager.h"
#include "WordClock.h"
#include "Effects.h"

// Settings page: http://wortuhr.local in the home WiFi, or the captive portal of the setup hotspot.
class WebPortal
{
public:
    WebPortal(NetworkManager *network, WordClock *clock, fx::Effects *effects);
    void setup();
    void update();

private:
    WebServerType server;
    NetworkManager *network;
    WordClock *clock;
    fx::Effects *effects;
    bool mdnsStarted = false;

    void handleRoot();
    void handleSave();
    void handleSetTime();
    void handleWifiReset();
    void handleMode();
    void handleEgg();
    void handleEggSave();
    void handleEggTest();
    void handleCaptive();
    String page();
};

#endif
