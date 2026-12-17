#include "network.h"

#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <PubSubClient.h>
#include <time.h>

#include "app_state.h"
#include "settings.h"

// Time allowed to join the configured network before the access point starts.
static const unsigned long STA_CONNECT_TIMEOUT_MS = 20000;
// While the access point is up, retry the configured network this often
// (only when nobody is connected to the access point, since a connection
// attempt makes the radio hop channels and disturbs the AP clients).
static const unsigned long STA_RETRY_INTERVAL_MS = 120000;
// Once back on the configured network, keep the access point for this long.
static const unsigned long AP_GRACE_MS = 60000;

static const unsigned long MQTT_RETRY_MIN_MS = 5000;
static const unsigned long MQTT_RETRY_MAX_MS = 60000;

enum class StaState
{
    Idle,
    Connecting,
    Connected
};

static StaState staState = StaState::Idle;
static unsigned long staAttemptStart = 0;
static unsigned long staConnectedAt = 0;
static unsigned long lastStaRetry = 0;

static bool apActive = false;
static bool servicesStarted = false;
static DNSServer dnsServer;

static String deviceId;
static String hostname;
static String apSsid;

static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);
static char mqttHost[96] = {0};      // PubSubClient keeps a pointer to it
static unsigned long lastMqttAttempt = 0;
static unsigned long mqttRetryDelay = MQTT_RETRY_MIN_MS;
static bool mqttAttempted = false;

// ---------------------------------------------------------------------------
// Wi-Fi
// ---------------------------------------------------------------------------

static void startAccessPoint()
{
    if (apActive)
        return;

    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSsid.c_str(), AP_PASSWORD);
    delay(100);
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(53, "*", WiFi.softAPIP());
    apActive = true;

    LOGF("[WiFi] Access point \"%s\" started, IP %s\n", apSsid.c_str(), WiFi.softAPIP().toString().c_str());
}

static void stopAccessPoint()
{
    if (!apActive)
        return;

    dnsServer.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apActive = false;

    LOGF("[WiFi] Access point stopped\n");
}

static void beginStation()
{
    WiFi.disconnect(false);
    WiFi.begin(settings.wifiSsid.c_str(), settings.wifiPass.c_str());
    staState = StaState::Connecting;
    staAttemptStart = millis();

    LOGF("[WiFi] Connecting to \"%s\"...\n", settings.wifiSsid.c_str());
}

static void onStationConnected()
{
    LOGF("[WiFi] Connected to \"%s\", IP %s, RSSI %d\n", WiFi.SSID().c_str(),
         WiFi.localIP().toString().c_str(), WiFi.RSSI());

    if (!servicesStarted)
    {
        servicesStarted = true;
        configTime(0, 0, "pool.ntp.org", "time.google.com");
        if (MDNS.begin(hostname.c_str()))
            MDNS.addService("http", "tcp", 80);
    }

    mqttRetryDelay = MQTT_RETRY_MIN_MS;
    mqttAttempted = false;
}

void netBegin()
{
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char buf[13];
    snprintf(buf, sizeof(buf), "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    deviceId = buf;

    String suffix = deviceId.substring(8);
    hostname = "mqttairqsensor-" + suffix;
    hostname.toLowerCase();
    apSsid = String(PROJECT_NAME) + "-" + suffix;

    WiFi.persistent(false); // credentials are stored by us, not by the Wi-Fi driver
    WiFi.setHostname(hostname.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    if (settings.wifiSsid.length() > 0)
        beginStation();
    else
        startAccessPoint(); // nothing configured yet

    netMqttApplySettings();
}

static void wifiLoop()
{
    const unsigned long now = millis();
    const bool connected = WiFi.status() == WL_CONNECTED;

    switch (staState)
    {
    case StaState::Idle:
        if (settings.wifiSsid.length() > 0 && apActive && now - lastStaRetry > STA_RETRY_INTERVAL_MS &&
            WiFi.softAPgetStationNum() == 0)
        {
            lastStaRetry = now;
            beginStation();
        }
        break;

    case StaState::Connecting:
        if (connected)
        {
            staState = StaState::Connected;
            staConnectedAt = now;
            onStationConnected();
        }
        else if (now - staAttemptStart > STA_CONNECT_TIMEOUT_MS)
        {
            LOGF("[WiFi] Unable to connect, fallback access point\n");
            WiFi.disconnect(false); // stop retrying in the background
            staState = StaState::Idle;
            lastStaRetry = now;
            startAccessPoint();
        }
        break;

    case StaState::Connected:
        if (!connected)
        {
            LOGF("[WiFi] Connection lost\n");
            beginStation();
        }
        else if (apActive && now - staConnectedAt > AP_GRACE_MS && WiFi.softAPgetStationNum() == 0)
        {
            stopAccessPoint();
        }
        break;
    }

    if (apActive)
        dnsServer.processNextRequest();
}

bool netStaConnected() { return staState == StaState::Connected && WiFi.status() == WL_CONNECTED; }
bool netStaConnecting() { return staState == StaState::Connecting; }
bool netApActive() { return apActive; }
String netApSsid() { return apSsid; }
String netHostname() { return hostname; }
String netDeviceId() { return deviceId; }

// ---------------------------------------------------------------------------
// MQTT
// ---------------------------------------------------------------------------

void netMqttApplySettings()
{
    if (mqtt.connected())
        mqtt.disconnect();

    strlcpy(mqttHost, settings.mqttHost.c_str(), sizeof(mqttHost));
    mqtt.setServer(mqttHost, settings.mqttPort);
    mqtt.setKeepAlive(60);
    mqtt.setSocketTimeout(5);
    mqtt.setBufferSize(512);

    mqttRetryDelay = MQTT_RETRY_MIN_MS;
    mqttAttempted = false;
}

bool netMqttEnabled() { return mqttHost[0] != '\0'; }
bool netMqttConnected() { return mqtt.connected(); }
int netMqttState() { return mqtt.state(); }

const char *netMqttStateText()
{
    if (!netMqttEnabled())
        return "Désactivé";
    if (!netStaConnected())
        return "En attente du Wi-Fi";
    switch (mqtt.state())
    {
    case MQTT_CONNECTED:
        return "Connecté";
    case MQTT_CONNECTION_TIMEOUT:
        return "Délai dépassé";
    case MQTT_CONNECTION_LOST:
        return "Connexion perdue";
    case MQTT_CONNECT_FAILED:
        return "Broker injoignable";
    case MQTT_DISCONNECTED:
        return mqttAttempted ? "Déconnecté" : "Connexion…";
    case MQTT_CONNECT_BAD_PROTOCOL:
        return "Protocole refusé";
    case MQTT_CONNECT_BAD_CLIENT_ID:
        return "Client ID refusé";
    case MQTT_CONNECT_UNAVAILABLE:
        return "Broker indisponible";
    case MQTT_CONNECT_BAD_CREDENTIALS:
        return "Identifiants refusés";
    case MQTT_CONNECT_UNAUTHORIZED:
        return "Non autorisé";
    default:
        return "Inconnu";
    }
}

String netMqttDefaultTopic() { return "sensors/" + deviceId; }

String netMqttTopic()
{
    return settings.mqttTopic.length() > 0 ? settings.mqttTopic : netMqttDefaultTopic();
}

bool netMqttPublish(const char *payload)
{
    if (!mqtt.connected())
        return false;
    return mqtt.publish(netMqttTopic().c_str(), payload);
}

static void mqttLoop()
{
    if (!netMqttEnabled() || !netStaConnected())
    {
        if (mqtt.connected())
            mqtt.disconnect();
        return;
    }

    if (mqtt.connected())
    {
        mqtt.loop();
        return;
    }

    const unsigned long now = millis();
    if (mqttAttempted && now - lastMqttAttempt < mqttRetryDelay)
        return;

    mqttAttempted = true;
    lastMqttAttempt = now;
    LOGF("[MQTT] Connecting to %s:%u...\n", mqttHost, settings.mqttPort);

    const char *user = settings.mqttUser.length() ? settings.mqttUser.c_str() : nullptr;
    const char *pass = settings.mqttPass.length() ? settings.mqttPass.c_str() : nullptr;

    if (mqtt.connect(deviceId.c_str(), user, pass))
    {
        LOGF("[MQTT] Connected\n");
        mqttRetryDelay = MQTT_RETRY_MIN_MS;
    }
    else
    {
        mqttRetryDelay = min(mqttRetryDelay * 2, MQTT_RETRY_MAX_MS);
        LOGF("[MQTT] Failed, rc=%d, retry in %lus\n", mqtt.state(), mqttRetryDelay / 1000);
    }
}

void netLoop()
{
    wifiLoop();
    mqttLoop();
}
