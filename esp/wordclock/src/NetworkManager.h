#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <Arduino.h>
#include <time.h>

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#else
#include <WiFi.h>
#include <HTTPClient.h>
#endif

class NetworkManager
{
public:
    NetworkManager(const char *ssid, const char *password, const char *timezone, const char *ntpServer);
    void setup();
    void update();
    struct tm getLocalTimeStruct();
    bool downloadGIF(const char *gifUrl);
    uint8_t *getGifBuffer();
    size_t getGifBufferSize();

private:
    const char *ssid;
    const char *password;
    const char *timezone;
    const char *ntpServer;
    unsigned long lastSyncTime;
    const unsigned long syncInterval = 86400000;
    uint8_t *gifBuffer = nullptr;
    size_t gifBufferSize = 0;

    void syncTimeWithNTP();
    uint8_t *handleDownloadGIFResponse(HTTPClient &http, int gifSize);
};

#endif
