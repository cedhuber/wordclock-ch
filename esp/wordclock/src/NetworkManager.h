#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <Arduino.h>
#include <time.h>
#include <DNSServer.h>

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
typedef ESP8266WiFiMulti WiFiMultiType;
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#else
#include <WiFi.h>
#include <WiFiMulti.h>
typedef WiFiMulti WiFiMultiType;
#include <HTTPClient.h>
#endif

// WiFi, NTP time and the setup hotspot.
// Up to WIFI_COUNT saved networks, the strongest one in reach is used.
// Without working WiFi credentials the clock opens the hotspot SETUP_AP_NAME with a captive portal.
class NetworkManager
{
public:
    NetworkManager(const char *timezone, const char *ntpServer);
    void setup();
    void update();
    struct tm getLocalTimeStruct();
    bool hasTime();
    void setTime(time_t epochUtc); // used by the web UI when there is no internet
    bool isConnected();
    bool isSetupMode() { return setupMode; }
    String localIp();

    bool downloadGIF(const char *gifUrl);
    uint8_t *getGifBuffer();
    size_t getGifBufferSize();

private:
    const char *timezone;
    const char *ntpServer;
    unsigned long lastSyncTime;
    unsigned long lastConnectAttempt;
    unsigned long lastConnected = 0;
    WiFiMultiType multi;
    const unsigned long syncInterval = 86400000;
    bool setupMode = false;
    bool ntpStarted = false;
    DNSServer dnsServer;
    uint8_t *gifBuffer = nullptr;
    size_t gifBufferSize = 0;

    bool connectWiFi(unsigned long timeoutMs);
    void startSetupAP();
    void stopSetupAP();
    void syncTimeWithNTP();
    uint8_t *handleDownloadGIFResponse(HTTPClient &http, int gifSize);
};

#endif
