#include "WebPortal.h"
#include "Settings.h"
#include "ClockSettings.h"
#include "SerialHelper.h"
#if defined(ESP8266)
#include <ESP8266mDNS.h>
#else
#include <ESPmDNS.h>
#endif

WebPortal::WebPortal(NetworkManager *network, WordClock *clock, fx::Effects *effects)
    : server(80), network(network), clock(clock), effects(effects) {}

void WebPortal::setup()
{
    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/save", HTTP_POST, [this]() { handleSave(); });
    server.on("/settime", HTTP_POST, [this]() { handleSetTime(); });
    server.on("/wifireset", HTTP_POST, [this]() { handleWifiReset(); });
    server.on("/mode", HTTP_POST, [this]() { handleMode(); });
    server.on("/herz", HTTP_GET, [this]() { handleEgg(); });
    server.on("/herz", HTTP_POST, [this]() { handleEggSave(); });
    server.on("/herz/test", HTTP_POST, [this]() { handleEggTest(); });
    server.onNotFound([this]() { handleCaptive(); });
    server.begin();
}

void WebPortal::update()
{
    if (!mdnsStarted && network->isConnected())
    {
        mdnsStarted = MDNS.begin(HOSTNAME);
        if (mdnsStarted)
            MDNS.addService("http", "tcp", 80);
    }
#if defined(ESP8266)
    if (mdnsStarted)
        MDNS.update();
#endif
    server.handleClient();
}

// Every unknown URL leads to the settings page. This makes phones open it by
// themselves when they join the setup hotspot.
void WebPortal::handleCaptive()
{
    server.sendHeader("Location", String("http://") + network->localIp() + "/", true);
    server.send(302, "text/plain", "");
}

static String htmlEscape(const char *s)
{
    String out;
    for (; *s; ++s)
    {
        switch (*s)
        {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&#39;"; break;
        default: out += *s;
        }
    }
    return out;
}

static String hourOptions(uint8_t selected)
{
    String out;
    for (int h = 0; h < 24; ++h)
    {
        out += "<option value='" + String(h) + "'" + (h == selected ? " selected" : "") + ">";
        out += (h < 10 ? "0" : "") + String(h) + ":00</option>";
    }
    return out;
}

static String pageHead()
{
    String h;
    h += F("<!DOCTYPE html><html lang='de'><head><meta charset='utf-8'>"
           "<meta name='viewport' content='width=device-width,initial-scale=1'><title>Wortuhr</title><style>"
           "body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:16px;max-width:480px;margin:auto}"
           "h1{font-size:1.4em}fieldset{border:1px solid #333;border-radius:8px;margin:0 0 14px;padding:10px 14px}"
           "legend{color:#ffd68a}label{display:block;margin:10px 0 4px}input[type=range]{width:100%}"
           "input[type=text],input[type=password],select{width:100%;padding:8px;box-sizing:border-box;background:#222;color:#eee;border:1px solid #444;border-radius:6px}"
           "input[type=color]{width:70px;height:40px;border:none;background:none}"
           ".row{display:flex;gap:10px}.row>div{flex:1}.check{display:flex;gap:8px;align-items:center}.check label{margin:0}"
           "button{width:100%;padding:12px;font-size:1em;background:#ffd68a;color:#111;border:none;border-radius:8px;margin-top:4px}"
           ".muted{color:#888;font-size:.9em}</style></head><body>");
    return h;
}

String WebPortal::page()
{
    char color[8];
    snprintf(color, sizeof(color), "#%02x%02x%02x", settings.red, settings.green, settings.blue);
    struct tm now = network->getLocalTimeStruct();
    char timeText[6];
    snprintf(timeText, sizeof(timeText), "%02d:%02d", now.tm_hour, now.tm_min);

    String h;
    h.reserve(6000);
    h += pageHead();
    // Tap the title five times for the hidden easter egg page.
    h += F("<h1 onclick='if(++window.t>4)location=\"/herz\"' style='user-select:none'>Wortuhr</h1>"
           "<script>window.t=0</script><p class='muted'>");
    h += network->hasTime() ? String("Zeit: ") + timeText : String("Zeit noch unbekannt");
    h += network->isConnected() ? String(" &middot; WLAN ") + htmlEscape(WiFi.SSID().c_str()) + " (" + network->localIp() + ")"
                                : String(" &middot; Einrichtungs-Hotspot aktiv");
    h += F("</p>");

    // Effects and scrolling text: applied right away, the clock comes back after a restart.
    h += F("<form method='post' action='/mode'><fieldset><legend>Anzeige-Modus</legend><select name='mode' onchange='this.form.submit()'>");
    for (uint8_t m = 0; m < fx::MODE_COUNT; ++m)
    {
        h += "<option value='" + String(m) + "'" + (m == effects->mode() ? " selected" : "") + ">";
        h += fx::modeName(m);
        h += F("</option>");
    }
    h += F("</select><label>Lauftext <span class='muted'>(A-Z, 0-9, ÄÖÜ, * = Herz)</span></label><input type='text' name='text' maxlength='64' value='");
    h += htmlEscape(effectSettings.scrollText);
    h += F("'><label>Helligkeit Effekte: <span id='ev'>");
    h += String(effectSettings.brightness);
    h += F("</span>%</label><input type='range' min='1' max='100' name='fxb' value='");
    h += String(effectSettings.brightness);
    h += F("' oninput='ev.textContent=this.value'><p class='muted'>Volle Helligkeit über die ganze Fläche braucht viel Strom, "
           "am USB-Anschluss besser unter 30% bleiben.</p><button type='submit'>Anzeigen</button></fieldset></form>");

    h += F("<form method='post' action='/save'>");

    h += F("<fieldset><legend>Farbe</legend><div class='check'><input type='color' name='color' value='");
    h += color;
    h += F("'><input type='checkbox' id='rnd' name='random'");
    h += settings.randomColors ? " checked" : "";
    h += F("><label for='rnd'>Zufällige Farbe pro Wort</label></div></fieldset>");

    h += F("<fieldset><legend>Helligkeit</legend><label>Tag: <span id='dv'>");
    h += String(settings.dayBrightness);
    h += F("</span>%</label><input type='range' min='1' max='100' name='day' value='");
    h += String(settings.dayBrightness);
    h += F("' oninput='dv.textContent=this.value'><label>Nacht: <span id='nv'>");
    h += String(settings.nightBrightness);
    h += F("</span>% <span class='muted'>(0 = aus)</span></label><input type='range' min='0' max='100' name='night' value='");
    h += String(settings.nightBrightness);
    h += F("' oninput='nv.textContent=this.value'><div class='row'><div><label>Nacht ab</label><select name='ns'>");
    h += hourOptions(settings.nightStartHour);
    h += F("</select></div><div><label>bis</label><select name='ne'>");
    h += hourOptions(settings.nightEndHour);
    h += F("</select></div></div><p class='muted'>Gleiche Zeit bei ab und bis = kein Nachtmodus.</p></fieldset>");

    h += F("<fieldset><legend>Anzeige</legend><div class='check'><input type='checkbox' id='dots' name='dots'");
    h += settings.showMinuteDots ? " checked" : "";
    h += F("><label for='dots'>Minutenpunkte</label></div><div class='check'><input type='checkbox' id='fade' name='fade'");
    h += settings.fade ? " checked" : "";
    h += F("><label for='fade'>Sanft überblenden</label></div></fieldset>");

    h += F("<fieldset><legend>WLAN</legend>");
    for (int i = 0; i < WIFI_COUNT; ++i)
    {
        String n(i + 1);
        bool active = network->isConnected() && wifiSsid(i)[0] && WiFi.SSID() == wifiSsid(i);
        h += "<label>Netzwerk " + n + (active ? " &middot; verbunden" : "") + "</label><input type='text' name='ssid" + n +
             "' maxlength='32' placeholder='leer = nicht verwendet' value='";
        h += htmlEscape(wifiSsid(i));
        h += "'><input type='password' name='pass" + n + "' maxlength='64' placeholder='" +
             (wifiSsid(i)[0] ? "Passwort unverändert lassen" : "Passwort") + "' style='margin-top:6px'>";
    }
    h += F("<p class='muted'>Die Uhr nimmt das stärkste gespeicherte Netz. Nach einer WLAN-Änderung startet sie neu.</p></fieldset>"
           "<button type='submit'>Speichern</button></form>");

    h += F("<form method='post' action='/wifireset' style='margin-top:14px' "
           "onsubmit=\"return confirm('Alle 3 WLANs löschen? Die Uhr startet danach im Hotspot WORTUHR-SETUP.')\">"
           "<button type='submit' style='background:#733;color:#fff'>WLAN zurücksetzen</button></form>");

    if (!network->isConnected())
    {
        h += F("<form method='post' action='/settime' style='margin-top:14px'><input type='hidden' name='epoch' id='ep'>"
               "<button type='submit' onclick='ep.value=Math.floor(Date.now()/1000)'>Uhrzeit vom Handy übernehmen</button></form>");
    }
    h += F("</body></html>");
    return h;
}

void WebPortal::handleRoot()
{
    server.send(200, "text/html; charset=utf-8", page());
}

static uint8_t clampArg(WebServerType &server, const char *name, int lo, int hi, uint8_t fallback)
{
    if (!server.hasArg(name))
        return fallback;
    long v = server.arg(name).toInt();
    return (uint8_t)constrain(v, lo, hi);
}

void WebPortal::handleSave()
{
    if (server.hasArg("color"))
    {
        String c = server.arg("color");
        if (c.length() == 7 && c[0] == '#')
        {
            uint32_t v = strtoul(c.c_str() + 1, nullptr, 16);
            settings.red = (v >> 16) & 0xFF;
            settings.green = (v >> 8) & 0xFF;
            settings.blue = v & 0xFF;
        }
    }
    settings.randomColors = server.hasArg("random");
    settings.dayBrightness = clampArg(server, "day", 1, 100, settings.dayBrightness);
    settings.nightBrightness = clampArg(server, "night", 0, 100, settings.nightBrightness);
    settings.nightStartHour = clampArg(server, "ns", 0, 23, settings.nightStartHour);
    settings.nightEndHour = clampArg(server, "ne", 0, 23, settings.nightEndHour);
    settings.showMinuteDots = server.hasArg("dots");
    settings.fade = server.hasArg("fade");

    // WiFi: an empty password field keeps the stored password for the same network,
    // an empty network name clears the slot.
    bool wifiChanged = false;
    for (int i = 0; i < WIFI_COUNT; ++i)
    {
        String n(i + 1);
        if (!server.hasArg("ssid" + n))
            continue;
        String ssid = server.arg("ssid" + n);
        String pass = server.arg("pass" + n);
        ssid.trim();
        if (ssid.length() > 0 && ssid == wifiSsid(i) && pass.length() == 0)
            pass = wifiPassword(i);
        wifiChanged |= setWifi(i, ssid.c_str(), pass.c_str());
    }
    if (wifiChanged)
        wifiExtra.save();

    settings.save();
    clock->invalidate();

    if (wifiChanged)
    {
        server.send(200, "text/html; charset=utf-8",
                    F("<!DOCTYPE html><meta charset='utf-8'><meta name='viewport' content='width=device-width'>"
                      "<body style='font-family:sans-serif;background:#111;color:#eee;padding:16px'>"
                      "<h2>Gespeichert</h2><p>Die Uhr startet neu und verbindet sich mit dem WLAN. "
                      "Danach erreichst du sie unter <b>http://" HOSTNAME ".local</b>.</p></body>"));
        delay(1000);
        ESP.restart();
        return;
    }
    server.sendHeader("Location", "/", true);
    server.send(303, "text/plain", "");
}

void WebPortal::handleWifiReset()
{
    for (int i = 0; i < WIFI_COUNT; ++i)
        setWifi(i, "", "");
    settings.save();
    wifiExtra.save();
    server.send(200, "text/html; charset=utf-8",
                F("<!DOCTYPE html><meta charset='utf-8'><meta name='viewport' content='width=device-width'>"
                  "<body style='font-family:sans-serif;background:#111;color:#eee;padding:16px'>"
                  "<h2>WLAN gelöscht</h2><p>Die Uhr startet neu und öffnet den Hotspot <b>" SETUP_AP_NAME "</b>. "
                  "Damit verbinden und <b>http://192.168.4.1</b> aufrufen.</p></body>"));
    delay(1000);
    ESP.restart();
}

void WebPortal::handleSetTime()
{
    if (server.hasArg("epoch"))
    {
        time_t epoch = (time_t)strtoul(server.arg("epoch").c_str(), nullptr, 10);
        if (epoch > 1700000000)
        {
            network->setTime(epoch);
            clock->invalidate();
        }
    }
    server.sendHeader("Location", "/", true);
    server.send(303, "text/plain", "");
}

void WebPortal::handleMode()
{
    EffectSettings before = effectSettings;
    if (server.hasArg("text"))
    {
        String text = server.arg("text");
        text.trim();
        if (text.length() < sizeof(effectSettings.scrollText))
        {
            memset(effectSettings.scrollText, 0, sizeof(effectSettings.scrollText));
            strncpy(effectSettings.scrollText, text.c_str(), sizeof(effectSettings.scrollText) - 1);
        }
    }
    effectSettings.brightness = clampArg(server, "fxb", 1, 100, effectSettings.brightness);
    if (memcmp(&before, &effectSettings, sizeof(EffectSettings)) != 0) // spare the flash
        effectSettings.save();
    effects->setText(effectSettings.scrollText);
    effects->setMode(clampArg(server, "mode", 0, fx::MODE_COUNT - 1, effects->mode()));
    clock->invalidate();
    server.sendHeader("Location", "/", true);
    server.send(303, "text/plain", "");
}

// Hidden page (no link, five taps on the title): when to show ECH HA DI GÄRN.
void WebPortal::handleEgg()
{
    char when[17], color[8];
    snprintf(when, sizeof(when), "%04u-%02u-%02uT%02u:%02u", easterEgg.year, easterEgg.month, easterEgg.day, easterEgg.hour, easterEgg.minute);
    snprintf(color, sizeof(color), "#%02x%02x%02x", easterEgg.red, easterEgg.green, easterEgg.blue);
    static const char *const REPEAT[] = {"Einmalig", "Jedes Jahr", "Jeden Tag"};

    String h;
    h.reserve(3500);
    h += pageHead();
    h += F("<h1>&hearts; Geheimnis</h1><p class='muted'>Zur gewählten Zeit leuchtet statt der Uhrzeit die versteckte Botschaft "
           "<b>ECH HA DI GÄRN</b>.</p><form method='post' action='/herz'><fieldset><legend>Botschaft</legend>"
           "<div class='check'><input type='checkbox' id='on' name='on'");
    h += easterEgg.enabled ? " checked" : "";
    h += F("><label for='on'>Aktiv</label></div><label>Datum und Uhrzeit</label>"
           "<input type='datetime-local' name='when' required style='width:100%;padding:8px;box-sizing:border-box;background:#222;color:#eee;border:1px solid #444;border-radius:6px' value='");
    h += when;
    h += F("'><label>Wiederholen</label><select name='rep'>");
    for (uint8_t i = 0; i < 3; ++i)
    {
        h += "<option value='" + String(i) + "'" + (i == easterEgg.repeat ? " selected" : "") + ">";
        h += REPEAT[i];
        h += F("</option>");
    }
    h += F("</select><p class='muted'>Bei «Jedes Jahr» zählen nur Tag und Monat, bei «Jeden Tag» nur die Uhrzeit.</p>"
           "<label>Dauer: <span id='dm'>");
    h += String(easterEgg.durationMinutes);
    h += F("</span> Minuten</label><input type='range' min='1' max='240' name='dur' value='");
    h += String(easterEgg.durationMinutes);
    h += F("' oninput='dm.textContent=this.value'><label>Farbe</label><input type='color' name='color' value='");
    h += color;
    h += F("'></fieldset><button type='submit'>Speichern</button></form>"
           "<form method='post' action='/herz/test' style='margin-top:14px'><button type='submit'>20 Sekunden testen</button></form>"
           "<p><a href='/' style='color:#ffd68a'>&larr; zurück</a></p></body></html>");
    server.send(200, "text/html; charset=utf-8", h);
}

void WebPortal::handleEggSave()
{
    easterEgg.enabled = server.hasArg("on");
    unsigned y, mo, d, hh, mi;
    if (sscanf(server.arg("when").c_str(), "%u-%u-%uT%u:%u", &y, &mo, &d, &hh, &mi) == 5 &&
        y >= 2000 && y <= 2100 && mo >= 1 && mo <= 12 && d >= 1 && d <= 31 && hh < 24 && mi < 60)
    {
        easterEgg.year = y;
        easterEgg.month = mo;
        easterEgg.day = d;
        easterEgg.hour = hh;
        easterEgg.minute = mi;
    }
    easterEgg.repeat = clampArg(server, "rep", 0, 2, easterEgg.repeat);
    easterEgg.durationMinutes = clampArg(server, "dur", 1, 240, easterEgg.durationMinutes);
    String c = server.arg("color");
    if (c.length() == 7 && c[0] == '#')
    {
        uint32_t v = strtoul(c.c_str() + 1, nullptr, 16);
        easterEgg.red = (v >> 16) & 0xFF;
        easterEgg.green = (v >> 8) & 0xFF;
        easterEgg.blue = v & 0xFF;
    }
    easterEgg.save();
    clock->invalidate();
    server.sendHeader("Location", "/herz", true);
    server.send(303, "text/plain", "");
}

void WebPortal::handleEggTest()
{
    clock->previewEasterEgg(20000);
    server.sendHeader("Location", "/herz", true);
    server.send(303, "text/plain", "");
}
