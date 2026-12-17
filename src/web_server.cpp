#include "web_server.h"

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <time.h>

#include "app_state.h"
#include "led.h"
#include "network.h"
#include "ota.h"
#include "settings.h"
#include "web_page.h"

static WebServer server(80);
static unsigned long restartAt = 0;

static void sendJson(const JsonDocument &doc, int code = 200)
{
    String out;
    serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(code, "application/json", out);
}

static void sendOk(const char *message)
{
    JsonDocument doc;
    doc["ok"] = true;
    doc["message"] = message;
    sendJson(doc);
}

static void sendError(int code, const char *message)
{
    JsonDocument doc;
    doc["ok"] = false;
    doc["message"] = message;
    sendJson(doc, code);
}

static void scheduleRestart() { restartAt = millis() + 1500; }

// --- captive portal ---------------------------------------------------------

// When a client of the access point asks for any other host (OS connectivity
// checks, typed URL...), redirect it to the configuration page.
static bool captivePortalRedirect()
{
    if (!netApActive())
        return false;

    const String host = server.hostHeader();
    const String apIp = WiFi.softAPIP().toString();
    if (host == apIp || host == WiFi.localIP().toString() || host.startsWith(netHostname()))
        return false;

    server.sendHeader("Location", "http://" + apIp + "/", true);
    server.send(302, "text/plain", "");
    return true;
}

// --- handlers ---------------------------------------------------------------

static void handleRoot()
{
    if (captivePortalRedirect())
        return;
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
}

static void handleStatus()
{
    JsonDocument doc;
    const unsigned long now = millis();

    JsonObject dev = doc["device"].to<JsonObject>();
    dev["name"] = PROJECT_NAME;
    dev["version"] = FW_VERSION;
    dev["id"] = netDeviceId();
    dev["hostname"] = netHostname();
    dev["uptime"] = now / 1000;
    dev["heap"] = ESP.getFreeHeap();
    dev["built"] = __DATE__ " " __TIME__;
    dev["partition"] = otaRunningPartition();
    dev["ota_pending"] = otaPendingVerify();
    const time_t t = time(nullptr);
    if (t > 1700000000)
        dev["time"] = (uint32_t)t;

    JsonObject wifi = doc["wifi"].to<JsonObject>();
    wifi["configured"] = settings.wifiSsid.length() > 0;
    wifi["ssid"] = settings.wifiSsid;
    wifi["connected"] = netStaConnected();
    wifi["connecting"] = netStaConnecting();
    if (netStaConnected())
    {
        wifi["ip"] = WiFi.localIP().toString();
        wifi["rssi"] = WiFi.RSSI();
    }
    wifi["ap"] = netApActive();
    if (netApActive())
    {
        wifi["ap_ssid"] = netApSsid();
        wifi["ap_ip"] = WiFi.softAPIP().toString();
        wifi["ap_clients"] = WiFi.softAPgetStationNum();
    }

    JsonObject mqtt = doc["mqtt"].to<JsonObject>();
    mqtt["enabled"] = netMqttEnabled();
    mqtt["connected"] = netMqttConnected();
    mqtt["state"] = netMqttStateText();
    mqtt["host"] = settings.mqttHost;
    mqtt["port"] = settings.mqttPort;
    mqtt["topic"] = netMqttTopic();
    mqtt["interval"] = settings.publishInterval;
    mqtt["count"] = app.publishCount;
    if (app.lastPublishMs)
        mqtt["last_publish"] = (now - app.lastPublishMs) / 1000;

    JsonObject s = doc["sensors"].to<JsonObject>();
    s["aht_ok"] = app.ahtOk;
    s["ens_ok"] = app.ensOk;
    s["has_data"] = app.hasData;
    if (!isnan(app.temperature))
    {
        s["temperature"] = serialized(String(app.temperature, 1));
        s["humidity"] = serialized(String(app.humidity, 1));
    }
    if (app.hasData)
    {
        s["eco2"] = app.eco2;
        s["tvoc"] = app.tvoc;
        s["aqi"] = app.aqi;
        s["validity"] = app.validity;
    }
    if (app.lastReadMs)
        s["age"] = (now - app.lastReadMs) / 1000;

    const LedState led = ledState();
    JsonObject l = doc["led"].to<JsonObject>();
    char hex[8];
    snprintf(hex, sizeof(hex), "#%06lX", (unsigned long)led.rgb);
    l["color"] = hex;
    l["mode"] = ledModeName(led.mode);
    l["code"] = led.code;
    l["label"] = led.label;
    l["brightness"] = settings.ledBrightness;
    const uint32_t out = ledOutputColor();
    JsonArray rgb = l["output"].to<JsonArray>();
    rgb.add((out >> 16) & 0xFF);
    rgb.add((out >> 8) & 0xFF);
    rgb.add(out & 0xFF);
    if (app.hasData)
        l["score"] = serialized(String(airQualityScore(), 2));

    sendJson(doc);
}

static void handleGetConfig()
{
    JsonDocument doc;
    doc["wifi_ssid"] = settings.wifiSsid;
    doc["wifi_pass_set"] = settings.wifiPass.length() > 0;
    doc["mqtt_host"] = settings.mqttHost;
    doc["mqtt_port"] = settings.mqttPort;
    doc["mqtt_user"] = settings.mqttUser;
    doc["mqtt_pass_set"] = settings.mqttPass.length() > 0;
    doc["mqtt_topic"] = settings.mqttTopic;
    doc["mqtt_default_topic"] = netMqttDefaultTopic();
    doc["interval"] = settings.publishInterval;
    doc["led_brightness"] = settings.ledBrightness;
    doc["ap_ssid"] = netApSsid();
    sendJson(doc);
}

static void handleSaveWifi()
{
    String ssid = server.arg("ssid");
    ssid.trim();
    const String pass = server.arg("pass");

    if (ssid.isEmpty() || ssid.length() > 32)
        return sendError(400, "Nom de réseau (SSID) invalide.");
    if (pass.length() > 0 && (pass.length() < 8 || pass.length() > 63))
        return sendError(400, "Le mot de passe Wi-Fi doit contenir de 8 à 63 caractères.");

    // An empty password keeps the stored one for the same network.
    const bool keepPass = pass.isEmpty() && ssid == settings.wifiSsid;
    settings.wifiSsid = ssid;
    if (!keepPass)
        settings.wifiPass = pass;
    settingsSaveWifi();

    sendOk("Wi-Fi enregistré. Redémarrage en cours…");
    scheduleRestart();
}

static void handleSaveMqtt()
{
    String host = server.arg("host");
    host.trim();
    String topic = server.arg("topic");
    topic.trim();
    const long port = server.hasArg("port") ? server.arg("port").toInt() : 1883;
    const long interval = server.hasArg("interval") ? server.arg("interval").toInt() : 30;

    if (host.length() > 95)
        return sendError(400, "Adresse du broker trop longue.");
    if (port < 1 || port > 65535)
        return sendError(400, "Port invalide (1 à 65535).");
    if (interval < 5 || interval > 3600)
        return sendError(400, "Intervalle invalide (5 à 3600 s).");
    if (topic.indexOf('#') >= 0 || topic.indexOf('+') >= 0)
        return sendError(400, "Le topic ne doit pas contenir # ni +.");

    settings.mqttHost = host;
    settings.mqttPort = port;
    settings.mqttUser = server.arg("user");
    if (server.arg("clear_pass") == "1")
        settings.mqttPass = "";
    else if (server.arg("pass").length() > 0)
        settings.mqttPass = server.arg("pass"); // empty field keeps the stored password
    settings.mqttTopic = topic;
    settings.publishInterval = interval;
    settingsSaveMqtt();
    netMqttApplySettings();

    sendOk(host.isEmpty() ? "MQTT désactivé." : "Réglages MQTT enregistrés, reconnexion…");
}

static void handleSaveDevice()
{
    if (server.hasArg("led_brightness"))
    {
        const long b = server.arg("led_brightness").toInt();
        settings.ledBrightness = constrain(b, 0, 255);
    }
    settingsSaveDevice();
    sendOk("Réglages enregistrés.");
}

static void handleScan()
{
    const int16_t n = WiFi.scanComplete();
    JsonDocument doc;

    if (n == WIFI_SCAN_FAILED)
    {
        WiFi.scanNetworks(true);
        doc["scanning"] = true;
    }
    else if (n == WIFI_SCAN_RUNNING)
    {
        doc["scanning"] = true;
    }
    else
    {
        doc["scanning"] = false;
        JsonArray list = doc["networks"].to<JsonArray>();
        for (int i = 0; i < n; i++)
        {
            const String ssid = WiFi.SSID(i);
            if (ssid.isEmpty())
                continue;

            // keep only the strongest entry of each SSID
            bool duplicate = false;
            for (JsonObject o : list)
            {
                if (ssid == o["ssid"].as<const char *>())
                {
                    duplicate = true;
                    break;
                }
            }
            if (duplicate)
                continue;

            JsonObject o = list.add<JsonObject>();
            o["ssid"] = ssid;
            o["rssi"] = WiFi.RSSI(i);
            o["secure"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
        }
        WiFi.scanDelete(); // the next request starts a new scan
    }
    sendJson(doc);
}

static void handleRestart()
{
    sendOk("Redémarrage…");
    scheduleRestart();
}

static void handleFactoryReset()
{
    settingsFactoryReset();
    sendOk("Réglages effacés. Redémarrage en point d'accès…");
    scheduleRestart();
}

// True once a multipart file part started in the current /api/update request.
static bool updateFileReceived = false;

// Firmware upload (multipart/form-data, field "firmware"): data arrives chunk by chunk.
static void handleUpdateUpload(HTTPUpload &upload)
{
    switch (upload.status)
    {
    case UPLOAD_FILE_START:
        LOGF("[OTA] Receiving %s\n", upload.filename.c_str());
        updateFileReceived = true;
        otaUploadStart();
        break;
    case UPLOAD_FILE_WRITE:
        otaUploadWrite(upload.buf, upload.currentSize);
        break;
    case UPLOAD_FILE_END:
        otaUploadEnd();
        break;
    case UPLOAD_FILE_ABORTED: // the request ends here, without handleUpdateDone()
        updateFileReceived = false;
        otaUploadAbort();
        break;
    }
    ledUpdate(); // keep the LED alive during the transfer
}

static void handleUpdateDone()
{
    const bool fileReceived = updateFileReceived;
    updateFileReceived = false;

    if (!fileReceived)
        sendError(400, "Aucun fichier reçu (envoyez le firmware en multipart/form-data).");
    else if (otaUploadSucceeded())
    {
        server.sendHeader("Connection", "close");
        sendOk("Mise à jour installée. Redémarrage…");
        scheduleRestart();
    }
    else
    {
        otaUploadAbort();
        sendError(400, otaUploadError());
    }
}

// server.on(uri, method, fn, ufn) also routes non-multipart POST bodies to ufn
// ("raw" mode), where server.upload() is null and crashes (Arduino-ESP32 2.0.x).
// This handler accepts multipart uploads only.
class UpdateRequestHandler : public RequestHandler
{
public:
    bool canHandle(HTTPMethod method, String uri) override { return method == HTTP_POST && uri == "/api/update"; }
    bool canUpload(String uri) override { return uri == "/api/update"; }
    bool handle(WebServer &, HTTPMethod method, String uri) override
    {
        if (!canHandle(method, uri))
            return false;
        handleUpdateDone();
        return true;
    }
    void upload(WebServer &, String uri, HTTPUpload &upload) override
    {
        if (canUpload(uri))
            handleUpdateUpload(upload);
    }
};

static void handleNotFound()
{
    if (captivePortalRedirect())
        return;
    server.send(404, "text/plain", "Not found");
}

void webBegin()
{
    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/status", HTTP_GET, handleStatus);
    server.on("/api/config", HTTP_GET, handleGetConfig);
    server.on("/api/wifi", HTTP_POST, handleSaveWifi);
    server.on("/api/mqtt", HTTP_POST, handleSaveMqtt);
    server.on("/api/device", HTTP_POST, handleSaveDevice);
    server.on("/api/scan", HTTP_GET, handleScan);
    server.on("/api/restart", HTTP_POST, handleRestart);
    server.on("/api/reset", HTTP_POST, handleFactoryReset);
    server.addHandler(new UpdateRequestHandler());
    server.onNotFound(handleNotFound);
    server.begin();
}

void webLoop()
{
    server.handleClient();

    if (restartAt && (long)(millis() - restartAt) > 0)
    {
        delay(100);
        ESP.restart();
    }
}
