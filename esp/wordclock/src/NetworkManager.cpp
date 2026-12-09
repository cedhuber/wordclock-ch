#include "NetworkManager.h"
#include "SerialHelper.h"
#include "Settings.h"
#include "ClockSettings.h"

#define MAX_GIF_SIZE 32768 // 32KB limit

NetworkManager::NetworkManager(const char *timezone, const char *ntpServer)
    : timezone(timezone), ntpServer(ntpServer), lastSyncTime(0), lastConnectAttempt(0), gifBuffer(nullptr), gifBufferSize(0) {}

static const char *wifiSsid()
{
    return settings.wifiSsid[0] ? settings.wifiSsid : WIFI_SSID;
}

static const char *wifiPassword()
{
    return settings.wifiSsid[0] ? settings.wifiPassword : WIFI_PASSWORD;
}

void NetworkManager::setup()
{
    // Apply the time zone right away, so a time set via the web UI is shown correctly.
    setenv("TZ", timezone, 1);
    tzset();

    WiFi.persistent(false);
    WiFi.setHostname(HOSTNAME);
    if (wifiSsid()[0] && connectWiFi(20000))
    {
        syncTimeWithNTP();
    }
    else
    {
        startSetupAP();
    }
}

bool NetworkManager::connectWiFi(unsigned long timeoutMs)
{
    SERIAL_PRINT("Connecting to WiFi ");
    SERIAL_PRINTLN(wifiSsid());
    WiFi.mode(setupMode ? WIFI_AP_STA : WIFI_STA);
    WiFi.begin(wifiSsid(), wifiPassword());
    lastConnectAttempt = millis();
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs)
    {
        delay(250);
        SERIAL_PRINT(".");
    }
    bool ok = WiFi.status() == WL_CONNECTED;
    SERIAL_PRINTLN(ok ? " connected" : " failed");
    return ok;
}

void NetworkManager::startSetupAP()
{
    WiFi.mode(wifiSsid()[0] ? WIFI_AP_STA : WIFI_AP);
    WiFi.softAP(SETUP_AP_NAME);
    dnsServer.start(53, "*", WiFi.softAPIP());
    setupMode = true;
    SERIAL_PRINT("Setup hotspot open: ");
    SERIAL_PRINTLN(SETUP_AP_NAME);
}

void NetworkManager::stopSetupAP()
{
    dnsServer.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    setupMode = false;
    SERIAL_PRINTLN("Setup hotspot closed");
}

void NetworkManager::update()
{
    if (setupMode)
    {
        dnsServer.processNextRequest();
        if (WiFi.status() == WL_CONNECTED)
        {
            // Home WiFi is back: close the hotspot as soon as nobody uses it.
            if (!ntpStarted)
                syncTimeWithNTP();
            if (WiFi.softAPgetStationNum() == 0)
                stopSetupAP();
        }
        else if (wifiSsid()[0] && millis() - lastConnectAttempt > 60000)
        {
            // keep trying the home WiFi in the background
            lastConnectAttempt = millis();
            WiFi.begin(wifiSsid(), wifiPassword());
        }
        return;
    }

    if (millis() - lastSyncTime >= syncInterval && isConnected())
    {
        syncTimeWithNTP();
    }
}

bool NetworkManager::isConnected()
{
    return WiFi.status() == WL_CONNECTED;
}

String NetworkManager::localIp()
{
    return isConnected() ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
}

void NetworkManager::syncTimeWithNTP()
{
    // The POSIX time zone string handles summer/winter time automatically.
#if defined(ESP8266)
    configTime(timezone, ntpServer);
#else
    configTzTime(timezone, ntpServer);
#endif
    ntpStarted = true;

    // Wait up to 10 s for the first NTP answer.
    for (int i = 0; i < 20 && !hasTime(); ++i)
    {
        delay(500);
    }
    if (!hasTime())
    {
        SERIAL_PRINTLN("Failed to obtain time");
    }
    lastSyncTime = millis();
}

bool NetworkManager::hasTime()
{
    return time(nullptr) > 1700000000;
}

void NetworkManager::setTime(time_t epochUtc)
{
    struct timeval tv = {epochUtc, 0};
    settimeofday(&tv, nullptr);
}

struct tm NetworkManager::getLocalTimeStruct()
{
    struct tm timeinfo;
    time_t now = time(nullptr);
    localtime_r(&now, &timeinfo);
    return timeinfo;
}

bool NetworkManager::downloadGIF(const char *gifUrl)
{
    if (WiFi.status() == WL_CONNECTED)
    {
        HTTPClient http;
#if defined(ESP8266)
        static WiFiClientSecure client;
        client.setInsecure();
        http.begin(client, gifUrl);
#else
        http.begin(gifUrl);
#endif

        int httpResponseCode = http.GET();
        if (httpResponseCode == HTTP_CODE_OK)
        {
            int gifSize = http.getSize();

            if (gifSize > MAX_GIF_SIZE)
            {
                SERIAL_PRINTLN("GIF is too large. Max size allowed is 32KB.");
                http.end();
                return false;
            }

            gifBuffer = handleDownloadGIFResponse(http, gifSize);
            gifBufferSize = gifSize;
            http.end();
            return gifBuffer != nullptr;
        }
        else
        {
            SERIAL_PRINTLN("Failed to download GIF");
            http.end();
            return false;
        }
    }
    else
    {
        SERIAL_PRINTLN("WiFi not connected");
        return false;
    }
}

uint8_t *NetworkManager::handleDownloadGIFResponse(HTTPClient &http, int gifSize)
{
    WiFiClient *stream = http.getStreamPtr();

    if (gifSize > 0)
    {
        SERIAL_PRINTLN("Downloading GIF...");

        uint8_t *buffer = (uint8_t *)malloc(gifSize);
        if (buffer == nullptr)
        {
            SERIAL_PRINTLN("Memory allocation failed for GIF");
            return nullptr;
        }

        int bytesRead = 0;
        while (http.connected() && stream->available() > 0 && bytesRead < gifSize)
        {
            int byte = stream->read();
            buffer[bytesRead++] = byte;
        }

        SERIAL_PRINTLN("GIF downloaded and stored in memory");
        return buffer;
    }
    else
    {
        SERIAL_PRINTLN("No data available for GIF");
        return nullptr;
    }
}

uint8_t *NetworkManager::getGifBuffer()
{
    return gifBuffer;
}

size_t NetworkManager::getGifBufferSize()
{
    return gifBufferSize;
}
