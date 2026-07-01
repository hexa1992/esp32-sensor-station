#include <Arduino.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_sleep.h>
#include <esp_wifi.h>
#include <uri/UriGlob.h>
#include <cstring>
#include <math.h>

#include "version.h"
#include "web_page.h"

#ifndef VBATPIN
#if defined(A13)
#define VBATPIN A13
#else
#define VBATPIN 35
#endif
#endif

constexpr uint8_t DNS_PORT = 53;
constexpr uint32_t SENSOR_INTERVAL_MS = 2000;
constexpr uint32_t BATTERY_INTERVAL_MS = 5000;
constexpr uint32_t WIFI_RECONNECT_MS = 30000;
constexpr uint32_t MDNS_RETRY_MS = 5000;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 20000;
constexpr uint32_t WIFI_SCAN_CACHE_MS = 15000;
constexpr uint32_t WIFI_SCAN_REFRESH_GUARD_MS = 5000;
constexpr uint32_t WIFI_SCAN_FAST_MS_PER_CHANNEL = 180;
constexpr uint32_t WIFI_SCAN_DEEP_MS_PER_CHANNEL = 320;
constexpr uint32_t WIFI_SCAN_RADIO_RECOVERY_MS = 150;
constexpr uint32_t SETUP_CONNECT_GRACE_MS = 8000;
constexpr uint32_t WIFI_SETTINGS_CONNECT_GRACE_MS = 1500;
constexpr uint32_t WIFI_CREDENTIAL_DISCONNECT_MS = 500;
constexpr uint32_t WIFI_CREDENTIAL_TEST_TIMEOUT_MS = 20000;
constexpr uint32_t WIFI_FAILURE_RECONNECT_DELAY_MS = 1200;
constexpr uint32_t MQTT_CONNECT_TIMEOUT_MS = 6000;
constexpr uint32_t MQTT_ACK_TIMEOUT_MS = 3000;
constexpr uint8_t MEASUREMENT_SAMPLE_COUNT = 7;
constexpr uint32_t MEASUREMENT_SAMPLE_GAP_MS = 90;
constexpr uint32_t MEASUREMENT_SETTLE_MS = 250;
constexpr uint8_t RSSI_SAMPLE_COUNT = 5;
constexpr uint32_t RSSI_SAMPLE_GAP_MS = 40;
constexpr uint32_t MIN_MEASUREMENT_INTERVAL_SEC = 60;
constexpr uint32_t MAX_MEASUREMENT_INTERVAL_SEC = 86400;
constexpr uint32_t DEFAULT_MEASUREMENT_INTERVAL_SEC = 900;
constexpr float DEFAULT_BATTERY_CAPACITY_MAH = 500.0f;
constexpr float DEFAULT_BATTERY_USABLE_PERCENT = 85.0f;
constexpr float DEFAULT_EST_ACTIVE_CURRENT_MA = 140.0f;
constexpr float DEFAULT_EST_ACTIVE_SECONDS = 2.0f;
constexpr float DEFAULT_EST_SLEEP_CURRENT_MA = 0.26f;
constexpr float MIN_BATTERY_CAPACITY_MAH = 50.0f;
constexpr float MAX_BATTERY_CAPACITY_MAH = 10000.0f;
constexpr float MIN_BATTERY_USABLE_PERCENT = 40.0f;
constexpr float MAX_BATTERY_USABLE_PERCENT = 100.0f;
constexpr float MIN_EST_ACTIVE_CURRENT_MA = 20.0f;
constexpr float MAX_EST_ACTIVE_CURRENT_MA = 500.0f;
constexpr float MIN_EST_ACTIVE_SECONDS = 1.0f;
constexpr float MAX_EST_ACTIVE_SECONDS = 120.0f;
constexpr float MIN_EST_SLEEP_CURRENT_MA = 0.01f;
constexpr float MAX_EST_SLEEP_CURRENT_MA = 20.0f;
constexpr float BATTERY_DIVIDER = 2.0f;
constexpr float MIN_BATTERY_CAL_FACTOR = 0.75f;
constexpr float MAX_BATTERY_CAL_FACTOR = 1.25f;
constexpr float DEFAULT_BATTERY_FULL_VOLTAGE = 4.20f;
constexpr float MIN_BATTERY_FULL_VOLTAGE = 3.90f;
constexpr float MAX_BATTERY_FULL_VOLTAGE = 4.35f;
constexpr uint8_t I2C_SDA_PIN = SDA;
constexpr uint8_t I2C_SCL_PIN = SCL;
constexpr uint32_t I2C_CLOCK_HZ = 100000;
constexpr uint8_t I2C_RECOVERY_CLOCKS = 9;
constexpr uint8_t DEFAULT_SHT45_ADDRESS = 0x44;
constexpr uint8_t DEFAULT_LM75_ADDRESS = 0x48;
constexpr uint8_t SHT45_MEASURE_HIGH_PRECISION = 0xFD;
constexpr const char *AP_PASSWORD = "sht45-setup";
constexpr const char *DEVICE_NAME = "ESP32 SHT45";
constexpr const char *MDNS_NAME = "sht45";
constexpr const char *OTA_PASSWORD = "sht45-update";
constexpr const char *DEFAULT_MQTT_TOPIC_PREFIX = "sht45";
constexpr const char *FACTORY_SLEEP_SEEN_KEY = "factorySeen";
constexpr uint16_t DEFAULT_MQTT_PORT = 1883;
constexpr size_t DEBUG_LOG_CAPACITY = 6144;
constexpr uint8_t STATUS_LED_PIN = 13;
constexpr uint32_t DEFAULT_IDLE_SLEEP_MINUTES = 30;
constexpr uint32_t MAX_IDLE_SLEEP_MINUTES = 1440;
constexpr uint32_t DEFAULT_STATUS_LED_DURATION_SECONDS = 3;
constexpr uint32_t MAX_STATUS_LED_DURATION_SECONDS = 30;

struct BatteryPoint
{
  float voltage;
  float percent;
};

enum class WifiScanState : uint8_t
{
  Idle,
  FastRunning,
  DeepRunning,
  Ready,
  Failed,
};

enum class WifiCredentialTestState : uint8_t
{
  Idle,
  Scheduled,
  Connecting,
  Succeeded,
  Failed,
};

enum class WifiCredentialTestPurpose : uint8_t
{
  None,
  Setup,
  Settings,
};

struct RuntimeSettings
{
  String mqttHost;
  uint16_t mqttPort;
  String mqttUser;
  String mqttPassword;
  String mqttTopic;
  String mqttClientId;
  bool mqttRetain;
  bool haDiscovery;
  uint32_t intervalSec;
  bool lowPowerEnabled;
  float batteryCapacityMah;
  float batteryUsablePercent;
  float estimatedActiveCurrentMa;
  float estimatedActiveSeconds;
  float estimatedSleepCurrentMa;
};

static const BatteryPoint BATTERY_CURVE[] = {
    {3.20f, 0.0f},
    {3.45f, 5.0f},
    {3.60f, 12.0f},
    {3.70f, 25.0f},
    {3.80f, 45.0f},
    {3.90f, 65.0f},
    {4.00f, 82.0f},
    {4.10f, 94.0f},
    {4.20f, 100.0f},
};

WebServer server(80);
DNSServer dnsServer;
Preferences preferences;

String preferenceString(const char *key, const String &fallback = "")
{
  return preferences.isKey(key) ? preferences.getString(key, fallback) : fallback;
}

String apSsid;
String hostName;
String mdnsHostName = MDNS_NAME;
String deviceDisplayName = "SHT45 Station";
String adminPassword;
String savedSsid;
String savedPassword;
String sensorMessage = "Noch keine Messung";
String sensorType = "sht45";
uint8_t sensorI2cAddress = DEFAULT_SHT45_ADDRESS;
int32_t wifiTxPowerValue = WIFI_POWER_19_5dBm;
uint32_t idleSleepMinutes = DEFAULT_IDLE_SLEEP_MINUTES;
bool statusLedEnabled = true;
uint32_t statusLedDurationSeconds = DEFAULT_STATUS_LED_DURATION_SECONDS;

bool sensorAvailable = false;
bool setupComplete = false;
bool mdnsStarted = false;
bool wasStationConnected = false;
bool otaAuthorized = false;
bool otaHasError = false;
bool otaShouldRestart = false;
bool lowPowerCycleScheduled = false;
bool statusLedActive = false;
bool statusLedTestActive = false;
bool measurementLedMode = false;
bool stationConnectScheduled = false;
bool wifiCredentialDisconnectIssued = false;
bool wifiRadioRecoveryNeeded = false;
String otaMessage = "";
String wifiScanCache;
WifiScanState wifiScanState = WifiScanState::Idle;
WifiCredentialTestState wifiCredentialTestState = WifiCredentialTestState::Idle;
WifiCredentialTestPurpose wifiCredentialTestPurpose = WifiCredentialTestPurpose::None;
String pendingWifiSsid;
String pendingWifiPassword;
String pendingDeviceName;
String pendingLocalName;
String pendingAdminPassword;
String pendingSensorType;
String wifiCredentialTestMessage;
uint8_t pendingSensorAddress = DEFAULT_SHT45_ADDRESS;
char debugLogBuffer[DEBUG_LOG_CAPACITY] = {};
size_t debugLogLength = 0;
float temperatureC = NAN;
float humidityPercent = NAN;
float dewPointC = NAN;
float batteryRawVoltage = NAN;
float batteryVoltage = NAN;
float batteryPercent = NAN;
float batteryCalibrationFactor = 1.0f;
float batteryFullVoltage = DEFAULT_BATTERY_FULL_VOLTAGE;
float averagedRssiDbm = NAN;
uint8_t averagedSensorSamples = 0;
uint8_t averagedBatterySamples = 0;

uint32_t lastSensorRead = 0;
uint32_t lastBatteryRead = 0;
uint32_t lastWifiAttempt = 0;
uint32_t lastMdnsAttempt = 0;
uint32_t lowPowerCycleAt = 0;
uint32_t lastActivityMs = 0;
uint32_t statusLedOffAt = 0;
uint32_t stationConnectAt = 0;
uint32_t wifiScanCacheAt = 0;
uint32_t wifiCredentialTestAt = 0;
uint32_t wifiCredentialTestStartedAt = 0;
uint8_t wifiScanRecoveryAttempts = 0;

void setupRoutes();
void sendJson(uint16_t status, const String &json);
void connectStation();
void cancelWifiScan();
bool wifiCredentialTestActive();
void updateWifiCredentialTest();
void handleWifiConnectionStatus();
void startMdns();
void updateMdns();
void handleFirmwareDone();
void handleFirmwareUpload();
void handleGetSettings();
void handleSaveSettings();
void handleMqttTest();
void handlePowerStart();
void handlePowerStop();
void handleBatteryCalibrate();
void handleBatteryCalibrationReset();
void handleSetupStatus();
void handleSetupComplete();
void handleFactoryReset();
void handleDebugLog();
void handleDebugClear();
void handleGetHardwareSettings();
void handleSaveHardwareSettings();
void handleI2cScan();
void handleStatusLedTest();
void handleAuthCheck();
bool performLowPowerCycle();
void updateSensor(bool force = false);
void updateBattery(bool force = false);

bool sensorSupportsHumidity()
{
  return sensorType == "sht45";
}

String sensorModelName()
{
  return sensorType == "lm75" ? "LM75" : "SHT45";
}

String sensorAddressHex()
{
  char buffer[5];
  snprintf(buffer, sizeof(buffer), "0x%02X", sensorI2cAddress);
  return String(buffer);
}

String i2cAddressHex(uint8_t address)
{
  char buffer[5];
  snprintf(buffer, sizeof(buffer), "0x%02X", address);
  return String(buffer);
}

uint8_t defaultSensorAddress(const String &type)
{
  return type == "lm75" ? DEFAULT_LM75_ADDRESS : DEFAULT_SHT45_ADDRESS;
}

bool wifiTxPowerIsValid(int32_t value)
{
  switch (value)
  {
  case WIFI_POWER_MINUS_1dBm:
  case WIFI_POWER_2dBm:
  case WIFI_POWER_5dBm:
  case WIFI_POWER_7dBm:
  case WIFI_POWER_8_5dBm:
  case WIFI_POWER_11dBm:
  case WIFI_POWER_13dBm:
  case WIFI_POWER_15dBm:
  case WIFI_POWER_17dBm:
  case WIFI_POWER_19_5dBm:
    return true;
  default:
    return false;
  }
}

float wifiTxPowerDbm(int32_t value)
{
  return static_cast<float>(value) / 4.0f;
}

void applyWifiTxPower()
{
  if (!wifiTxPowerIsValid(wifiTxPowerValue))
    wifiTxPowerValue = WIFI_POWER_19_5dBm;
  WiFi.setTxPower(static_cast<wifi_power_t>(wifiTxPowerValue));
}

void markActivity()
{
  lastActivityMs = millis();
}

void stopStatusLed()
{
  digitalWrite(STATUS_LED_PIN, LOW);
  statusLedActive = false;
  statusLedTestActive = false;
}

void showStatusLed(uint32_t durationSeconds = 0, bool force = false)
{
  if (!statusLedEnabled && !force)
  {
    stopStatusLed();
    return;
  }

  uint32_t seconds = durationSeconds > 0 ? durationSeconds : statusLedDurationSeconds;
  seconds = constrain(seconds, 1UL, MAX_STATUS_LED_DURATION_SECONDS);
  digitalWrite(STATUS_LED_PIN, HIGH);
  statusLedActive = true;
  statusLedTestActive = force;
  statusLedOffAt = millis() + seconds * 1000UL;
}

void updateStatusLed()
{
  if (!measurementLedMode && !statusLedTestActive)
  {
    bool ledOn = WiFi.status() == WL_CONNECTED || ((millis() / 500UL) % 2UL == 0);
    digitalWrite(STATUS_LED_PIN, ledOn ? HIGH : LOW);
    statusLedActive = ledOn;
    return;
  }

  if (statusLedActive && static_cast<int32_t>(millis() - statusLedOffAt) >= 0)
  {
    stopStatusLed();
  }
}

float clampFloat(float value, float low, float high)
{
  if (value < low)
    return low;
  if (value > high)
    return high;
  return value;
}

float preferenceFloat(const char *key, float fallback, float low, float high)
{
  float value = preferences.getFloat(key, fallback);
  if (!isfinite(value))
    return fallback;
  return clampFloat(value, low, high);
}

bool parseFloatArg(const char *name, float &value)
{
  if (!server.hasArg(name))
    return false;

  String raw = server.arg(name);
  raw.trim();
  raw.replace(',', '.');
  if (raw.length() == 0)
    return false;

  char *end = nullptr;
  float parsed = strtof(raw.c_str(), &end);
  if (end == raw.c_str() || !isfinite(parsed))
    return false;

  while (*end == ' ')
    end++;
  if (*end != '\0')
    return false;

  value = parsed;
  return true;
}

String chipSuffix()
{
  uint64_t mac = ESP.getEfuseMac();
  char suffix[7];
  snprintf(suffix, sizeof(suffix), "%02X%02X%02X",
           static_cast<uint8_t>((mac >> 24) & 0xFF),
           static_cast<uint8_t>((mac >> 32) & 0xFF),
           static_cast<uint8_t>((mac >> 40) & 0xFF));
  return String(suffix);
}

String legacyChipSuffix()
{
  uint64_t mac = ESP.getEfuseMac();
  char suffix[7];
  snprintf(suffix, sizeof(suffix), "%06X", static_cast<uint32_t>(mac & 0xFFFFFF));
  return String(suffix);
}

String fullChipId()
{
  uint64_t mac = ESP.getEfuseMac();
  char id[13];
  snprintf(id, sizeof(id), "%02X%02X%02X%02X%02X%02X",
           static_cast<uint8_t>(mac & 0xFF),
           static_cast<uint8_t>((mac >> 8) & 0xFF),
           static_cast<uint8_t>((mac >> 16) & 0xFF),
           static_cast<uint8_t>((mac >> 24) & 0xFF),
           static_cast<uint8_t>((mac >> 32) & 0xFF),
           static_cast<uint8_t>((mac >> 40) & 0xFF));
  return String(id);
}

void appendDebugLog(const String &message)
{
  String entry;
  entry.reserve(message.length() + 24);
  entry += "[";
  entry += String(millis() / 1000.0f, 3);
  entry += " s] ";
  entry += message;
  entry += "\n";

  const char *source = entry.c_str();
  size_t sourceLength = entry.length();
  const size_t maxLength = DEBUG_LOG_CAPACITY - 1;

  if (sourceLength >= maxLength)
  {
    source += sourceLength - maxLength;
    sourceLength = maxLength;
    debugLogLength = 0;
  }
  else if (debugLogLength + sourceLength > maxLength)
  {
    size_t removeLength = debugLogLength + sourceLength - maxLength;
    memmove(debugLogBuffer, debugLogBuffer + removeLength, debugLogLength - removeLength);
    debugLogLength -= removeLength;
  }

  memcpy(debugLogBuffer + debugLogLength, source, sourceLength);
  debugLogLength += sourceLength;
  debugLogBuffer[debugLogLength] = '\0';
}

void debugLog(const String &message)
{
  Serial.println(message);
  appendDebugLog(message);
}

String jsonEscape(const String &value)
{
  String escaped;
  escaped.reserve(value.length() + 8);
  for (size_t i = 0; i < value.length(); i++)
  {
    char c = value.charAt(i);
    switch (c)
    {
    case '"':
      escaped += "\\\"";
      break;
    case '\\':
      escaped += "\\\\";
      break;
    case '\b':
      escaped += "\\b";
      break;
    case '\f':
      escaped += "\\f";
      break;
    case '\n':
      escaped += "\\n";
      break;
    case '\r':
      escaped += "\\r";
      break;
    case '\t':
      escaped += "\\t";
      break;
    default:
    {
      uint8_t byteValue = static_cast<uint8_t>(c);
      if (byteValue < 0x20)
      {
        char buffer[7];
        snprintf(buffer, sizeof(buffer), "\\u%04x", byteValue);
        escaped += buffer;
      }
      else
      {
        escaped += c;
      }
      break;
    }
    }
  }
  return escaped;
}

String jsonString(const String &value)
{
  return "\"" + jsonEscape(value) + "\"";
}

String jsonNumber(float value, uint8_t digits)
{
  if (isnan(value) || isinf(value))
    return "null";
  return String(value, static_cast<unsigned int>(digits));
}

String jsonBool(bool value)
{
  return value ? "true" : "false";
}

String normalizeLocalName(String value)
{
  value.trim();
  value.toLowerCase();

  String normalized;
  normalized.reserve(value.length());
  bool lastWasDash = false;

  for (size_t i = 0; i < value.length(); i++)
  {
    char c = value.charAt(i);
    bool isLetter = c >= 'a' && c <= 'z';
    bool isDigit = c >= '0' && c <= '9';
    bool isSeparator = c == '-' || c == '_' || c == ' ';

    if (isLetter || isDigit)
    {
      normalized += c;
      lastWasDash = false;
    }
    else if (isSeparator && normalized.length() > 0 && !lastWasDash)
    {
      normalized += '-';
      lastWasDash = true;
    }
  }

  while (normalized.endsWith("-"))
  {
    normalized.remove(normalized.length() - 1);
  }

  if (normalized.length() > 31)
  {
    normalized = normalized.substring(0, 31);
    while (normalized.endsWith("-"))
    {
      normalized.remove(normalized.length() - 1);
    }
  }

  return normalized;
}

bool localNameIsValid(const String &value)
{
  if (value.length() < 2 || value.length() > 31)
    return false;
  if (value.startsWith("-") || value.endsWith("-"))
    return false;
  for (size_t i = 0; i < value.length(); i++)
  {
    char c = value.charAt(i);
    bool isLetter = c >= 'a' && c <= 'z';
    bool isDigit = c >= '0' && c <= '9';
    if (!isLetter && !isDigit && c != '-')
      return false;
  }
  return true;
}

bool mqttClientIdIsValid(const String &value)
{
  if (value.length() == 0 || value.length() > 64)
    return false;
  for (size_t i = 0; i < value.length(); i++)
  {
    char c = value.charAt(i);
    bool alphaNumeric = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    if (!alphaNumeric && c != '-' && c != '_')
      return false;
  }
  return true;
}

bool mqttTopicIsValid(const String &value)
{
  return value.length() > 0 && value.length() <= 128 && value.indexOf('#') < 0 && value.indexOf('+') < 0;
}

String requestPassword()
{
  if (server.hasArg("adminPassword"))
    return server.arg("adminPassword");
  if (server.hasArg("token"))
    return server.arg("token");
  return "";
}

bool adminPasswordMatches()
{
  String provided = requestPassword();
  if (setupComplete && adminPassword.length() > 0)
  {
    return provided == adminPassword;
  }
  return provided == OTA_PASSWORD;
}

bool requireAdminPassword()
{
  if (adminPasswordMatches())
    return true;
  sendJson(401, "{\"ok\":false,\"message\":\"Loginpasswort ist falsch oder fehlt\"}");
  return false;
}

bool hasExistingConfiguration()
{
  return preferences.isKey("setupDone") ||
         preferences.isKey("ssid") ||
         preferences.isKey("adminPass") ||
         preferences.isKey("mdnsName") ||
         preferences.isKey("deviceName") ||
         preferences.isKey("sensorType");
}

bool shouldEnterFactorySleep()
{
  if (preferences.isKey(FACTORY_SLEEP_SEEN_KEY))
    return false;

  bool hasConfig = hasExistingConfiguration();
  preferences.putBool(FACTORY_SLEEP_SEEN_KEY, true);
  if (hasConfig)
  {
    debugLog("Factory-Mode übersprungen: vorhandene Konfiguration erkannt");
    return false;
  }

  return true;
}

void enterFactorySleep()
{
  debugLog("Factory-Mode: erster Boot nach dem Flash. Gerät schläft bis zum Reset.");
  stopStatusLed();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  btStop();
  delay(100);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  Serial.flush();
  esp_deep_sleep_start();
}

void handleAuthCheck()
{
  if (!requireAdminPassword())
    return;
  sendJson(200, "{\"ok\":true,\"message\":\"Login erfolgreich\"}");
}

String defaultMqttTopic()
{
  String suffix = hostName.length() > 0 ? hostName : "sht45";
  return String(DEFAULT_MQTT_TOPIC_PREFIX) + "/" + suffix;
}

RuntimeSettings loadRuntimeSettings()
{
  RuntimeSettings settings;
  settings.mqttHost = preferenceString("mqttHost");
  settings.mqttPort = static_cast<uint16_t>(preferences.getUInt("mqttPort", DEFAULT_MQTT_PORT));
  settings.mqttUser = preferenceString("mqttUser");
  settings.mqttPassword = preferenceString("mqttPass");
  settings.mqttTopic = preferenceString("mqttTopic", defaultMqttTopic());
  settings.mqttClientId = preferenceString("mqttClient", hostName);
  settings.mqttRetain = preferences.getBool("mqttRetain", true);
  settings.haDiscovery = preferences.getBool("haDisc", true);
  settings.intervalSec = preferences.getULong("intervalSec", DEFAULT_MEASUREMENT_INTERVAL_SEC);
  settings.lowPowerEnabled = preferences.getBool("lowPower", false);
  settings.batteryCapacityMah =
      preferenceFloat("batCapMah", DEFAULT_BATTERY_CAPACITY_MAH, MIN_BATTERY_CAPACITY_MAH, MAX_BATTERY_CAPACITY_MAH);
  settings.batteryUsablePercent =
      preferenceFloat("batUsePct", DEFAULT_BATTERY_USABLE_PERCENT, MIN_BATTERY_USABLE_PERCENT, MAX_BATTERY_USABLE_PERCENT);
  settings.estimatedActiveCurrentMa =
      preferenceFloat("actCurMa", DEFAULT_EST_ACTIVE_CURRENT_MA, MIN_EST_ACTIVE_CURRENT_MA, MAX_EST_ACTIVE_CURRENT_MA);
  settings.estimatedActiveSeconds =
      preferenceFloat("actSec", DEFAULT_EST_ACTIVE_SECONDS, MIN_EST_ACTIVE_SECONDS, MAX_EST_ACTIVE_SECONDS);
  settings.estimatedSleepCurrentMa =
      preferenceFloat("slpCurMa", DEFAULT_EST_SLEEP_CURRENT_MA, MIN_EST_SLEEP_CURRENT_MA, MAX_EST_SLEEP_CURRENT_MA);

  settings.mqttHost.trim();
  settings.mqttTopic.trim();
  settings.mqttClientId.trim();
  if (!mqttTopicIsValid(settings.mqttTopic))
    settings.mqttTopic = defaultMqttTopic();
  if (!mqttClientIdIsValid(settings.mqttClientId))
    settings.mqttClientId = hostName;
  settings.intervalSec = static_cast<uint32_t>(clampFloat(settings.intervalSec, MIN_MEASUREMENT_INTERVAL_SEC, MAX_MEASUREMENT_INTERVAL_SEC));
  if (settings.mqttPort == 0)
    settings.mqttPort = DEFAULT_MQTT_PORT;
  return settings;
}

float usableBatteryCapacityMah(const RuntimeSettings &settings)
{
  return settings.batteryCapacityMah * settings.batteryUsablePercent / 100.0f;
}

float estimatedAverageCurrentMa(const RuntimeSettings &settings)
{
  float cycleSeconds = max(static_cast<float>(settings.intervalSec), settings.estimatedActiveSeconds + 1.0f);
  float activeSeconds = min(settings.estimatedActiveSeconds, cycleSeconds);
  float sleepSeconds = max(0.0f, cycleSeconds - activeSeconds);
  return ((settings.estimatedActiveCurrentMa * activeSeconds) + (settings.estimatedSleepCurrentMa * sleepSeconds)) / cycleSeconds;
}

float estimateBatteryDays(const RuntimeSettings &settings)
{
  float cycleSeconds = max(static_cast<float>(settings.intervalSec), settings.estimatedActiveSeconds + 1.0f);
  float activeHours = settings.estimatedActiveSeconds / 3600.0f;
  float sleepHours = max(0.0f, cycleSeconds - settings.estimatedActiveSeconds) / 3600.0f;
  float mahPerCycle = (settings.estimatedActiveCurrentMa * activeHours) + (settings.estimatedSleepCurrentMa * sleepHours);
  if (mahPerCycle <= 0.0f)
    return NAN;
  float cycles = usableBatteryCapacityMah(settings) / mahPerCycle;
  return (cycles * cycleSeconds) / 86400.0f;
}

bool settingsReadyForLowPower(const RuntimeSettings &settings, String &message)
{
  if (savedSsid.length() == 0)
  {
    message = "WLAN ist nicht gespeichert";
    return false;
  }
  if (settings.mqttHost.length() == 0)
  {
    message = "MQTT Broker fehlt";
    return false;
  }
  if (settings.mqttTopic.length() == 0)
  {
    message = "MQTT Topic fehlt";
    return false;
  }
  if (settings.intervalSec < MIN_MEASUREMENT_INTERVAL_SEC)
  {
    message = "Messintervall ist zu kurz";
    return false;
  }
  message = "ok";
  return true;
}

String updateErrorText()
{
  const char *message = Update.errorString();
  if (message == nullptr || strlen(message) == 0)
    return "Update fehlgeschlagen";
  return String(message);
}

String wifiStatusText(wl_status_t status)
{
  switch (status)
  {
  case WL_CONNECTED:
    return "connected";
  case WL_NO_SSID_AVAIL:
    return "ssid_not_found";
  case WL_CONNECT_FAILED:
    return "connect_failed";
  case WL_CONNECTION_LOST:
    return "connection_lost";
  case WL_DISCONNECTED:
    return "disconnected";
  case WL_IDLE_STATUS:
    return "idle";
  default:
    return "unknown";
  }
}

String authModeText(wifi_auth_mode_t mode)
{
  switch (mode)
  {
  case WIFI_AUTH_OPEN:
    return "open";
  case WIFI_AUTH_WEP:
    return "wep";
  case WIFI_AUTH_WPA_PSK:
    return "wpa";
  case WIFI_AUTH_WPA2_PSK:
    return "wpa2";
  case WIFI_AUTH_WPA_WPA2_PSK:
    return "wpa_wpa2";
  case WIFI_AUTH_WPA2_ENTERPRISE:
    return "wpa2_enterprise";
  default:
    return "secure";
  }
}

float estimateBatteryPercent(float voltage)
{
  if (isnan(voltage) || isinf(voltage))
    return NAN;
  float curveVoltage = voltage;
  if (batteryFullVoltage > BATTERY_CURVE[0].voltage)
  {
    curveVoltage = BATTERY_CURVE[0].voltage +
                   (voltage - BATTERY_CURVE[0].voltage) *
                       (DEFAULT_BATTERY_FULL_VOLTAGE - BATTERY_CURVE[0].voltage) /
                       (batteryFullVoltage - BATTERY_CURVE[0].voltage);
  }
  const size_t pointCount = sizeof(BATTERY_CURVE) / sizeof(BATTERY_CURVE[0]);
  if (curveVoltage <= BATTERY_CURVE[0].voltage)
    return 0.0f;
  if (curveVoltage >= BATTERY_CURVE[pointCount - 1].voltage)
    return 100.0f;

  for (size_t i = 1; i < pointCount; i++)
  {
    if (curveVoltage <= BATTERY_CURVE[i].voltage)
    {
      float lowerVoltage = BATTERY_CURVE[i - 1].voltage;
      float upperVoltage = BATTERY_CURVE[i].voltage;
      float lowerPercent = BATTERY_CURVE[i - 1].percent;
      float upperPercent = BATTERY_CURVE[i].percent;
      float mix = (curveVoltage - lowerVoltage) / (upperVoltage - lowerVoltage);
      return clampFloat(lowerPercent + mix * (upperPercent - lowerPercent), 0.0f, 100.0f);
    }
  }
  return NAN;
}

String batteryState()
{
  if (isnan(batteryVoltage))
    return "unbekannt";
  if (batteryVoltage < 3.45f)
    return "kritisch";
  if (!isnan(batteryPercent) && batteryPercent < 20.0f)
    return "niedrig";
  if (!isnan(batteryPercent) && batteryPercent >= 95.0f)
    return "voll";
  return "normal";
}

void loadBatteryCalibration()
{
  float factor = preferences.isKey("batCal") ? preferences.getFloat("batCal", 1.0f) : 1.0f;
  if (isnan(factor) || isinf(factor) || factor < MIN_BATTERY_CAL_FACTOR || factor > MAX_BATTERY_CAL_FACTOR)
  {
    factor = 1.0f;
  }
  batteryCalibrationFactor = factor;

  float fullVoltage = preferences.isKey("batFullV")
                          ? preferences.getFloat("batFullV", DEFAULT_BATTERY_FULL_VOLTAGE)
                          : DEFAULT_BATTERY_FULL_VOLTAGE;
  if (isnan(fullVoltage) || isinf(fullVoltage) || fullVoltage < MIN_BATTERY_FULL_VOLTAGE ||
      fullVoltage > MAX_BATTERY_FULL_VOLTAGE)
  {
    fullVoltage = DEFAULT_BATTERY_FULL_VOLTAGE;
  }
  batteryFullVoltage = fullVoltage;
}

void loadDeviceIdentity(const String &suffix)
{
  setupComplete = preferences.getBool("setupDone", false);
  String defaultDisplayName = sensorType == "lm75" ? "LM75 Station" : "SHT45 Station";
  deviceDisplayName = preferenceString("deviceName", defaultDisplayName);
  deviceDisplayName.trim();
  if (deviceDisplayName.length() == 0)
    deviceDisplayName = defaultDisplayName;
  if (deviceDisplayName.length() > 40)
    deviceDisplayName = deviceDisplayName.substring(0, 40);

  String fallbackLocalName = String(sensorType == "lm75" ? "lm75-" : "sht45-") + suffix;
  fallbackLocalName.toLowerCase();
  String storedLocalName = preferenceString("mdnsName", fallbackLocalName);
  String legacyLocalName = String(sensorType == "lm75" ? "lm75-" : "sht45-") + legacyChipSuffix();
  legacyLocalName.toLowerCase();
  if (setupComplete && storedLocalName == legacyLocalName && storedLocalName != fallbackLocalName)
  {
    String oldLocalName = storedLocalName;
    storedLocalName = fallbackLocalName;
    preferences.putString("mdnsName", storedLocalName);

    if (preferenceString("mqttClient") == oldLocalName)
    {
      preferences.putString("mqttClient", storedLocalName);
    }
    String oldTopic = String(DEFAULT_MQTT_TOPIC_PREFIX) + "/" + oldLocalName;
    if (preferenceString("mqttTopic") == oldTopic)
    {
      preferences.putString("mqttTopic", String(DEFAULT_MQTT_TOPIC_PREFIX) + "/" + storedLocalName);
    }
    debugLog("Automatischen Alt-Namen migriert: " + oldLocalName + " -> " + storedLocalName);
  }
  mdnsHostName = normalizeLocalName(storedLocalName);
  if (!localNameIsValid(mdnsHostName))
    mdnsHostName = fallbackLocalName;
  hostName = mdnsHostName;

  adminPassword = preferenceString("adminPass");
}

bool parseI2cAddress(String value, uint8_t &address)
{
  value.trim();
  if (value.length() == 0)
    return false;

  int base = 10;
  if (value.startsWith("0x") || value.startsWith("0X"))
  {
    value = value.substring(2);
    base = 16;
  }
  else
  {
    for (size_t i = 0; i < value.length(); i++)
    {
      char c = value.charAt(i);
      if ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))
      {
        base = 16;
        break;
      }
    }
  }

  char *end = nullptr;
  long parsed = strtol(value.c_str(), &end, base);
  if (end == value.c_str() || *end != '\0' || parsed < 0x08 || parsed > 0x77)
    return false;
  address = static_cast<uint8_t>(parsed);
  return true;
}

void loadHardwareSettings()
{
  sensorType = preferenceString("sensorType", "sht45");
  sensorType.toLowerCase();
  if (sensorType != "sht45" && sensorType != "lm75")
    sensorType = "sht45";

  uint32_t storedAddress = preferences.getUInt("sensorAddr", defaultSensorAddress(sensorType));
  if (storedAddress < 0x08 || storedAddress > 0x77)
    storedAddress = defaultSensorAddress(sensorType);
  sensorI2cAddress = static_cast<uint8_t>(storedAddress);

  wifiTxPowerValue = preferences.getInt("wifiPower", WIFI_POWER_19_5dBm);
  if (!wifiTxPowerIsValid(wifiTxPowerValue))
    wifiTxPowerValue = WIFI_POWER_19_5dBm;

  idleSleepMinutes = preferences.getUInt("idleSleepMin", DEFAULT_IDLE_SLEEP_MINUTES);
  if (idleSleepMinutes > MAX_IDLE_SLEEP_MINUTES)
    idleSleepMinutes = DEFAULT_IDLE_SLEEP_MINUTES;

  statusLedEnabled = preferences.getBool("statusLed", true);
  statusLedDurationSeconds = preferences.getUInt("ledDuration", DEFAULT_STATUS_LED_DURATION_SECONDS);
  if (statusLedDurationSeconds < 1 || statusLedDurationSeconds > MAX_STATUS_LED_DURATION_SECONDS)
  {
    statusLedDurationSeconds = DEFAULT_STATUS_LED_DURATION_SECONDS;
  }
}

float calculateDewPoint(float tempC, float humidity)
{
  if (isnan(tempC) || isnan(humidity) || humidity <= 0.0f)
    return NAN;
  float boundedHumidity = clampFloat(humidity, 1.0f, 100.0f);
  const float a = 17.62f;
  const float b = 243.12f;
  float gamma = log(boundedHumidity / 100.0f) + ((a * tempC) / (b + tempC));
  return (b * gamma) / (a - gamma);
}

uint8_t sht45Crc(uint16_t value)
{
  uint8_t data[2] = {
      static_cast<uint8_t>(value >> 8),
      static_cast<uint8_t>(value & 0xFF),
  };
  uint8_t crc = 0xFF;

  for (uint8_t byteIndex = 0; byteIndex < 2; byteIndex++)
  {
    crc ^= data[byteIndex];
    for (uint8_t bit = 0; bit < 8; bit++)
    {
      crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x31) : static_cast<uint8_t>(crc << 1);
    }
  }

  return crc;
}

void configureI2cPins()
{
  pinMode(I2C_SDA_PIN, INPUT_PULLUP);
  pinMode(I2C_SCL_PIN, INPUT_PULLUP);
}

void beginI2cBus()
{
  configureI2cPins();
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_CLOCK_HZ);
  Wire.setClock(I2C_CLOCK_HZ);
  Wire.setTimeOut(50);
}

bool i2cBusLooksStuck()
{
  return digitalRead(I2C_SDA_PIN) == LOW || digitalRead(I2C_SCL_PIN) == LOW;
}

void recoverI2cBus(bool logMessage = true)
{
  Wire.end();
  configureI2cPins();
  delayMicroseconds(10);

  pinMode(I2C_SCL_PIN, OUTPUT_OPEN_DRAIN);
  digitalWrite(I2C_SCL_PIN, HIGH);
  for (uint8_t i = 0; i < I2C_RECOVERY_CLOCKS && digitalRead(I2C_SDA_PIN) == LOW; i++)
  {
    digitalWrite(I2C_SCL_PIN, LOW);
    delayMicroseconds(8);
    digitalWrite(I2C_SCL_PIN, HIGH);
    delayMicroseconds(8);
  }

  pinMode(I2C_SDA_PIN, OUTPUT_OPEN_DRAIN);
  digitalWrite(I2C_SDA_PIN, LOW);
  delayMicroseconds(8);
  digitalWrite(I2C_SCL_PIN, HIGH);
  delayMicroseconds(8);
  digitalWrite(I2C_SDA_PIN, HIGH);
  delayMicroseconds(8);

  beginI2cBus();
  if (logMessage)
    debugLog("I2C-Bus neu initialisiert");
}

bool probeSensor(bool recoverOnFailure = false)
{
  Wire.beginTransmission(sensorI2cAddress);
  if (Wire.endTransmission() == 0)
    return true;

  if (!recoverOnFailure && !i2cBusLooksStuck())
    return false;

  recoverI2cBus();
  Wire.beginTransmission(sensorI2cAddress);
  return Wire.endTransmission() == 0;
}

bool readSht45(float &tempC, float &humidity)
{
  Wire.beginTransmission(sensorI2cAddress);
  Wire.write(SHT45_MEASURE_HIGH_PRECISION);
  if (Wire.endTransmission() != 0)
    return false;

  delay(12);
  uint8_t received = Wire.requestFrom(sensorI2cAddress, static_cast<uint8_t>(6));
  if (received != 6)
  {
    while (Wire.available())
      Wire.read();
    return false;
  }

  uint8_t data[6];
  for (uint8_t i = 0; i < 6; i++)
  {
    data[i] = Wire.read();
  }

  uint16_t rawTemp = (static_cast<uint16_t>(data[0]) << 8) | data[1];
  uint16_t rawHumidity = (static_cast<uint16_t>(data[3]) << 8) | data[4];
  if (data[2] != sht45Crc(rawTemp) || data[5] != sht45Crc(rawHumidity))
    return false;

  tempC = -45.0f + 175.0f * (static_cast<float>(rawTemp) / 65535.0f);
  humidity = -6.0f + 125.0f * (static_cast<float>(rawHumidity) / 65535.0f);
  humidity = clampFloat(humidity, 0.0f, 100.0f);
  return true;
}

bool readLm75(float &tempC)
{
  Wire.beginTransmission(sensorI2cAddress);
  Wire.write(static_cast<uint8_t>(0x00));
  if (Wire.endTransmission(false) != 0)
    return false;

  uint8_t received = Wire.requestFrom(sensorI2cAddress, static_cast<uint8_t>(2));
  if (received != 2)
  {
    while (Wire.available())
      Wire.read();
    return false;
  }

  int16_t raw = static_cast<int16_t>((static_cast<uint16_t>(Wire.read()) << 8) | Wire.read());
  tempC = static_cast<float>(raw) / 256.0f;
  return tempC >= -55.0f && tempC <= 150.0f;
}

bool readSensorSample(float &tempC, float &humidity)
{
  if (!sensorAvailable)
    sensorAvailable = probeSensor();
  if (!sensorAvailable)
    return false;

  bool readOk = sensorType == "lm75" ? readLm75(tempC) : readSht45(tempC, humidity);
  if (readOk)
    return true;

  recoverI2cBus();
  sensorAvailable = probeSensor(false);
  if (!sensorAvailable)
    return false;

  return sensorType == "lm75" ? readLm75(tempC) : readSht45(tempC, humidity);
}

bool readBatteryRawSample(float &rawVoltage)
{
  constexpr uint8_t adcSamples = 16;
  uint32_t millivolts = 0;
  for (uint8_t i = 0; i < adcSamples; i++)
  {
    millivolts += analogReadMilliVolts(VBATPIN);
    delay(2);
  }

  float pinVoltage = (millivolts / static_cast<float>(adcSamples)) / 1000.0f;
  rawVoltage = pinVoltage * BATTERY_DIVIDER;
  return !isnan(rawVoltage) && !isinf(rawVoltage) && rawVoltage > 2.0f && rawVoltage < 5.0f;
}

float robustMean(float values[], uint8_t count)
{
  if (count == 0)
    return NAN;

  for (uint8_t i = 1; i < count; i++)
  {
    float value = values[i];
    int8_t position = static_cast<int8_t>(i) - 1;
    while (position >= 0 && values[position] > value)
    {
      values[position + 1] = values[position];
      position--;
    }
    values[position + 1] = value;
  }

  uint8_t start = count >= 5 ? 1 : 0;
  uint8_t end = count >= 5 ? count - 1 : count;
  float total = 0.0f;
  for (uint8_t i = start; i < end; i++)
    total += values[i];
  return total / static_cast<float>(end - start);
}

void applySensorValues(float tempC, float humidity)
{
  temperatureC = tempC;
  if (sensorSupportsHumidity())
  {
    humidityPercent = humidity;
    dewPointC = calculateDewPoint(temperatureC, humidityPercent);
  }
  else
  {
    humidityPercent = NAN;
    dewPointC = NAN;
  }
  sensorAvailable = true;
  sensorMessage = "ok";
}

void applyBatteryRawVoltage(float rawVoltage)
{
  batteryRawVoltage = rawVoltage;
  batteryVoltage = batteryRawVoltage * batteryCalibrationFactor;
  batteryPercent = estimateBatteryPercent(batteryVoltage);
}

void updateSensor(bool force)
{
  uint32_t now = millis();
  if (!force && lastSensorRead != 0 && now - lastSensorRead < SENSOR_INTERVAL_MS)
    return;
  lastSensorRead = now;

  if (!sensorAvailable)
  {
    sensorAvailable = probeSensor();
    if (!sensorAvailable)
    {
      sensorMessage = sensorModelName() + " bei " + sensorAddressHex() + " nicht gefunden";
      temperatureC = NAN;
      humidityPercent = NAN;
      dewPointC = NAN;
      return;
    }
  }

  float temp = NAN;
  float humidity = NAN;
  bool readOk = readSensorSample(temp, humidity);
  if (readOk)
  {
    applySensorValues(temp, humidity);
  }
  else
  {
    sensorAvailable = probeSensor();
    sensorMessage = sensorAvailable ? "Lesefehler" : sensorModelName() + " bei " + sensorAddressHex() + " nicht gefunden";
    temperatureC = NAN;
    humidityPercent = NAN;
    dewPointC = NAN;
  }
}

void updateBattery(bool force)
{
  uint32_t now = millis();
  if (!force && lastBatteryRead != 0 && now - lastBatteryRead < BATTERY_INTERVAL_MS)
    return;
  lastBatteryRead = now;

  float rawVoltage = NAN;
  if (readBatteryRawSample(rawVoltage))
    applyBatteryRawVoltage(rawVoltage);
}

bool collectAveragedMeasurements()
{
  float temperatures[MEASUREMENT_SAMPLE_COUNT];
  float humidities[MEASUREMENT_SAMPLE_COUNT];
  float batteryVoltages[MEASUREMENT_SAMPLE_COUNT];
  uint8_t sensorCount = 0;
  uint8_t humidityCount = 0;
  uint8_t batteryCount = 0;

  for (uint8_t sample = 0; sample < MEASUREMENT_SAMPLE_COUNT; sample++)
  {
    float temp = NAN;
    float humidity = NAN;
    if (readSensorSample(temp, humidity))
    {
      temperatures[sensorCount++] = temp;
      if (sensorSupportsHumidity())
        humidities[humidityCount++] = humidity;
    }
    else
    {
      sensorAvailable = probeSensor();
    }

    float rawVoltage = NAN;
    if (readBatteryRawSample(rawVoltage))
      batteryVoltages[batteryCount++] = rawVoltage;

    if (sample + 1 < MEASUREMENT_SAMPLE_COUNT)
      delay(MEASUREMENT_SAMPLE_GAP_MS);
  }

  averagedSensorSamples = sensorCount;
  averagedBatterySamples = batteryCount;
  lastSensorRead = millis();
  lastBatteryRead = lastSensorRead;

  if (sensorCount > 0 && (!sensorSupportsHumidity() || humidityCount > 0))
  {
    float meanTemperature = robustMean(temperatures, sensorCount);
    float meanHumidity = sensorSupportsHumidity() ? robustMean(humidities, humidityCount) : NAN;
    applySensorValues(meanTemperature, meanHumidity);
  }
  else
  {
    sensorMessage = sensorAvailable ? "Messreihe ohne gültigen Sensorwert"
                                    : sensorModelName() + " bei " + sensorAddressHex() + " nicht gefunden";
    temperatureC = NAN;
    humidityPercent = NAN;
    dewPointC = NAN;
  }

  if (batteryCount > 0)
  {
    applyBatteryRawVoltage(robustMean(batteryVoltages, batteryCount));
  }
  else
  {
    batteryRawVoltage = NAN;
    batteryVoltage = NAN;
    batteryPercent = NAN;
  }

  debugLog("Messreihe gemittelt: Sensor " + String(sensorCount) + "/" + String(MEASUREMENT_SAMPLE_COUNT) +
           ", Akku " + String(batteryCount) + "/" + String(MEASUREMENT_SAMPLE_COUNT));
  debugLog("Mittelwerte: Temperatur " + String(temperatureC, 2) + " °C, Akku " +
           String(batteryVoltage, 3) + " V");
  return sensorCount > 0 && batteryCount > 0;
}

void collectAveragedRssi()
{
  averagedRssiDbm = NAN;
  if (WiFi.status() != WL_CONNECTED)
    return;

  float samples[RSSI_SAMPLE_COUNT];
  uint8_t count = 0;
  for (uint8_t sample = 0; sample < RSSI_SAMPLE_COUNT; sample++)
  {
    int32_t rssi = WiFi.RSSI();
    if (rssi < 0 && rssi >= -127)
      samples[count++] = static_cast<float>(rssi);
    if (sample + 1 < RSSI_SAMPLE_COUNT)
      delay(RSSI_SAMPLE_GAP_MS);
  }
  if (count > 0)
  {
    averagedRssiDbm = robustMean(samples, count);
    debugLog("Gemitteltes WLAN-Signal: " + String(averagedRssiDbm, 1) + " dBm");
  }
}

bool wifiCredentialTestActive()
{
  return wifiCredentialTestState == WifiCredentialTestState::Scheduled ||
         wifiCredentialTestState == WifiCredentialTestState::Connecting;
}

void connectStation()
{
  if (savedSsid.length() == 0 || wifiCredentialTestActive())
    return;
  cancelWifiScan();
  WiFi.disconnect(false, false);
  WiFi.setHostname(hostName.c_str());
  WiFi.begin(savedSsid.c_str(), savedPassword.c_str());
  lastWifiAttempt = millis();
  debugLog("WLAN-Verbindung wird aufgebaut: " + savedSsid);
}

String wifiCredentialTestStateText()
{
  switch (wifiCredentialTestState)
  {
  case WifiCredentialTestState::Scheduled:
    return "scheduled";
  case WifiCredentialTestState::Connecting:
    return "connecting";
  case WifiCredentialTestState::Succeeded:
    return "success";
  case WifiCredentialTestState::Failed:
    return "failed";
  default:
    return "idle";
  }
}

void clearPendingWifiSecrets()
{
  pendingWifiPassword = "";
  pendingAdminPassword = "";
}

void failWifiCredentialTest(const String &message)
{
  WiFi.disconnect(false, false);
  wifiRadioRecoveryNeeded = true;
  wifiCredentialTestState = WifiCredentialTestState::Failed;
  wifiCredentialTestMessage = message;
  wifiCredentialTestStartedAt = 0;
  clearPendingWifiSecrets();
  wasStationConnected = false;
  debugLog("WLAN-Verbindungstest fehlgeschlagen: " + message);

  if (setupComplete && savedSsid.length() > 0)
  {
    stationConnectScheduled = true;
    stationConnectAt = millis() + WIFI_FAILURE_RECONNECT_DELAY_MS;
    debugLog("Bisheriges WLAN wird wiederhergestellt: " + savedSsid);
  }
}

void commitWifiCredentialTest()
{
  wifiRadioRecoveryNeeded = false;
  if (wifiCredentialTestPurpose == WifiCredentialTestPurpose::Setup)
  {
    preferences.putString("ssid", pendingWifiSsid);
    preferences.putString("password", pendingWifiPassword);
    preferences.putString("deviceName", pendingDeviceName);
    preferences.putString("mdnsName", pendingLocalName);
    preferences.putString("adminPass", pendingAdminPassword);
    preferences.putString("sensorType", pendingSensorType);
    preferences.putUInt("sensorAddr", pendingSensorAddress);
    preferences.putBool("setupDone", true);

    if (preferenceString("mqttTopic").length() == 0)
      preferences.putString("mqttTopic", String(DEFAULT_MQTT_TOPIC_PREFIX) + "/" + pendingLocalName);
    if (preferenceString("mqttClient").length() == 0)
      preferences.putString("mqttClient", pendingLocalName);

    savedSsid = pendingWifiSsid;
    savedPassword = pendingWifiPassword;
    deviceDisplayName = pendingDeviceName;
    adminPassword = pendingAdminPassword;
    mdnsHostName = pendingLocalName;
    hostName = pendingLocalName;
    sensorType = pendingSensorType;
    sensorI2cAddress = pendingSensorAddress;
    sensorAvailable = false;
    lastSensorRead = 0;
    setupComplete = true;
  }
  else
  {
    preferences.putString("ssid", pendingWifiSsid);
    preferences.putString("password", pendingWifiPassword);
    savedSsid = pendingWifiSsid;
    savedPassword = pendingWifiPassword;
  }

  if (mdnsStarted)
  {
    MDNS.end();
    mdnsStarted = false;
  }
  wasStationConnected = false;
  lastWifiAttempt = millis();
  wifiCredentialTestState = WifiCredentialTestState::Succeeded;
  wifiCredentialTestMessage = "WLAN-Verbindung geprüft und gespeichert";
  wifiCredentialTestStartedAt = 0;
  clearPendingWifiSecrets();
  debugLog("WLAN-Verbindungstest erfolgreich: " + savedSsid);
}

void beginWifiCredentialTest(WifiCredentialTestPurpose purpose, uint32_t graceMs)
{
  cancelWifiScan();
  stationConnectScheduled = false;
  wifiCredentialTestPurpose = purpose;
  wifiCredentialTestState = WifiCredentialTestState::Scheduled;
  wifiCredentialTestMessage = "WLAN-Verbindung wird vorbereitet";
  wifiCredentialTestAt = millis() + graceMs;
  wifiCredentialTestStartedAt = 0;
  wifiCredentialDisconnectIssued = false;
  debugLog("WLAN-Verbindungstest geplant: " + pendingWifiSsid);
}

void updateWifiCredentialTest()
{
  if (wifiCredentialTestState == WifiCredentialTestState::Scheduled)
  {
    if (static_cast<int32_t>(millis() - wifiCredentialTestAt) < 0)
      return;

    if (!wifiCredentialDisconnectIssued)
    {
      if (mdnsStarted)
      {
        MDNS.end();
        mdnsStarted = false;
      }
      wasStationConnected = false;
      WiFi.disconnect(false, false);
      wifiCredentialDisconnectIssued = true;
      wifiCredentialTestAt = millis() + WIFI_CREDENTIAL_DISCONNECT_MS;
      wifiCredentialTestMessage = "Bisherige WLAN-Verbindung wird getrennt";
      return;
    }

    const String &testHostName = wifiCredentialTestPurpose == WifiCredentialTestPurpose::Setup
                                     ? pendingLocalName
                                     : hostName;
    WiFi.setHostname(testHostName.c_str());
    WiFi.begin(pendingWifiSsid.c_str(), pendingWifiPassword.c_str());
    wifiCredentialTestStartedAt = millis();
    lastWifiAttempt = millis();
    wifiCredentialTestState = WifiCredentialTestState::Connecting;
    wifiCredentialTestMessage = "Verbindung mit " + pendingWifiSsid + " wird geprüft";
    debugLog("WLAN-Verbindungstest gestartet: " + pendingWifiSsid);
    return;
  }

  if (wifiCredentialTestState != WifiCredentialTestState::Connecting)
    return;

  wl_status_t status = WiFi.status();
  uint32_t elapsed = millis() - wifiCredentialTestStartedAt;
  if (elapsed >= 800 && status == WL_CONNECTED && WiFi.SSID() == pendingWifiSsid)
  {
    commitWifiCredentialTest();
    return;
  }

  if (elapsed > 1800 && status == WL_NO_SSID_AVAIL)
  {
    failWifiCredentialTest("WLAN wurde nicht gefunden. Prüfe SSID und 2,4-GHz-Empfang.");
    return;
  }
  if (elapsed > 1800 && status == WL_CONNECT_FAILED)
  {
    failWifiCredentialTest("Anmeldung fehlgeschlagen. Prüfe das WLAN-Passwort.");
    return;
  }
  if (elapsed >= WIFI_CREDENTIAL_TEST_TIMEOUT_MS)
  {
    failWifiCredentialTest("Verbindung nicht möglich. Prüfe Passwort, 2,4-GHz-WLAN und Signalstärke.");
  }
}

void startMdns()
{
  if (mdnsStarted || WiFi.status() != WL_CONNECTED)
    return;
  lastMdnsAttempt = millis();

  if (MDNS.begin(mdnsHostName.c_str()))
  {
    MDNS.setInstanceName(deviceDisplayName.c_str());
    MDNS.addService("http", "tcp", 80);
    mdnsStarted = true;
    debugLog("mDNS gestartet: http://" + mdnsHostName + ".local");
  }
  else
  {
    debugLog("mDNS konnte nicht gestartet werden");
  }
}

void updateMdns()
{
  bool connected = WiFi.status() == WL_CONNECTED;

  if (!connected)
  {
    if (mdnsStarted || wasStationConnected)
    {
      MDNS.end();
      mdnsStarted = false;
      debugLog("mDNS wurde gestoppt");
    }
    wasStationConnected = false;
    return;
  }

  if (!wasStationConnected)
  {
    debugLog("WLAN erfolgreich verbunden: " + WiFi.SSID());
  }
  wasStationConnected = true;
  if (!mdnsStarted && millis() - lastMdnsAttempt > MDNS_RETRY_MS)
  {
    startMdns();
  }
}

bool mqttWriteByte(WiFiClient &client, uint8_t value)
{
  return client.write(value) == 1;
}

bool mqttWriteRemainingLength(WiFiClient &client, size_t length)
{
  do
  {
    uint8_t encodedByte = length % 128;
    length /= 128;
    if (length > 0)
      encodedByte |= 128;
    if (!mqttWriteByte(client, encodedByte))
      return false;
  } while (length > 0);
  return true;
}

bool mqttWriteString(WiFiClient &client, const String &value)
{
  uint16_t length = static_cast<uint16_t>(value.length());
  if (!mqttWriteByte(client, static_cast<uint8_t>(length >> 8)))
    return false;
  if (!mqttWriteByte(client, static_cast<uint8_t>(length & 0xFF)))
    return false;
  return client.write(reinterpret_cast<const uint8_t *>(value.c_str()), length) == length;
}

bool mqttConnect(WiFiClient &client, const RuntimeSettings &settings)
{
  if (!client.connect(settings.mqttHost.c_str(), settings.mqttPort, MQTT_CONNECT_TIMEOUT_MS))
  {
    return false;
  }
  client.setTimeout(MQTT_CONNECT_TIMEOUT_MS / 1000);

  bool hasUser = settings.mqttUser.length() > 0 || settings.mqttPassword.length() > 0;
  bool hasPassword = settings.mqttPassword.length() > 0;
  uint8_t flags = 0x02;
  if (hasUser)
    flags |= 0x80;
  if (hasPassword)
    flags |= 0x40;

  size_t remainingLength = 10 + 2 + settings.mqttClientId.length();
  if (hasUser)
    remainingLength += 2 + settings.mqttUser.length();
  if (hasPassword)
    remainingLength += 2 + settings.mqttPassword.length();

  bool written = mqttWriteByte(client, 0x10);
  written &= mqttWriteRemainingLength(client, remainingLength);
  written &= mqttWriteString(client, "MQTT");
  written &= mqttWriteByte(client, 0x04);
  written &= mqttWriteByte(client, flags);
  written &= mqttWriteByte(client, 0x00);
  written &= mqttWriteByte(client, 0x1E);
  written &= mqttWriteString(client, settings.mqttClientId);
  if (hasUser)
    written &= mqttWriteString(client, settings.mqttUser);
  if (hasPassword)
    written &= mqttWriteString(client, settings.mqttPassword);
  if (!written)
    return false;

  uint32_t start = millis();
  while (client.available() < 4 && millis() - start < MQTT_CONNECT_TIMEOUT_MS)
  {
    updateStatusLed();
    delay(10);
  }

  if (client.available() < 4)
    return false;
  uint8_t response[4];
  size_t readCount = client.readBytes(response, sizeof(response));
  return readCount == sizeof(response) && response[0] == 0x20 && response[1] == 0x02 && response[3] == 0x00;
}

bool mqttPublish(WiFiClient &client, const String &topic, const String &payload, bool retain)
{
  if (!client.connected() || topic.length() == 0)
    return false;
  static uint16_t nextPacketId = 0;
  uint16_t packetId = ++nextPacketId;
  if (packetId == 0)
    packetId = ++nextPacketId;
  size_t remainingLength = 2 + topic.length() + 2 + payload.length();

  bool written = mqttWriteByte(client, retain ? 0x33 : 0x32);
  written &= mqttWriteRemainingLength(client, remainingLength);
  written &= mqttWriteString(client, topic);
  written &= mqttWriteByte(client, static_cast<uint8_t>(packetId >> 8));
  written &= mqttWriteByte(client, static_cast<uint8_t>(packetId & 0xFF));
  written &= client.write(reinterpret_cast<const uint8_t *>(payload.c_str()), payload.length()) == payload.length();
  if (!written)
  {
    debugLog("MQTT-Schreibfehler: " + topic);
    return false;
  }

  uint32_t start = millis();
  while (client.connected() && client.available() < 4 && millis() - start < MQTT_ACK_TIMEOUT_MS)
  {
    updateStatusLed();
    delay(5);
  }
  if (client.available() < 4)
  {
    debugLog("MQTT-PUBACK fehlt: " + topic);
    return false;
  }

  uint8_t response[4];
  size_t readCount = client.readBytes(response, sizeof(response));
  updateStatusLed();
  bool acknowledged =
      readCount == sizeof(response) && response[0] == 0x40 && response[1] == 0x02 &&
      response[2] == static_cast<uint8_t>(packetId >> 8) &&
      response[3] == static_cast<uint8_t>(packetId & 0xFF);
  if (!acknowledged)
    debugLog("Ungültiges MQTT-PUBACK: " + topic);
  return acknowledged;
}

void mqttDisconnect(WiFiClient &client)
{
  if (client.connected())
  {
    mqttWriteByte(client, 0xE0);
    mqttWriteByte(client, 0x00);
    delay(50);
  }
  client.stop();
}

String mqttStateTopic(const RuntimeSettings &settings)
{
  return settings.mqttTopic + "/state";
}

String mqttAvailabilityTopic(const RuntimeSettings &settings)
{
  return settings.mqttTopic + "/availability";
}

String deviceJson(const RuntimeSettings &settings)
{
  String json;
  json.reserve(220);
  json += "\"device\":{";
  json += "\"identifiers\":[\"" + jsonEscape(settings.mqttClientId) + "\"],";
  json += "\"name\":" + jsonString(deviceDisplayName) + ",";
  json += "\"manufacturer\":\"Adafruit / Espressif\",";
  json += "\"model\":" + jsonString(String("ESP32 Feather HUZZAH32 + ") + sensorModelName()) + ",";
  json += "\"sw_version\":" + jsonString(FIRMWARE_VERSION);
  json += "}";
  return json;
}

bool publishDiscoverySensor(WiFiClient &client, const RuntimeSettings &settings, const String &objectId, const String &name,
                            const String &deviceClass, const String &stateClass, const String &unit,
                            const String &valueTemplate)
{
  String uniqueId = settings.mqttClientId + "_" + objectId;
  String topic = "homeassistant/sensor/" + uniqueId + "/config";
  String payload;
  payload.reserve(520);
  payload += "{";
  payload += "\"name\":" + jsonString(name) + ",";
  payload += "\"unique_id\":" + jsonString(uniqueId) + ",";
  payload += "\"state_topic\":" + jsonString(mqttStateTopic(settings)) + ",";
  payload += "\"value_template\":" + jsonString(valueTemplate) + ",";
  if (deviceClass.length() > 0)
    payload += "\"device_class\":" + jsonString(deviceClass) + ",";
  if (stateClass.length() > 0)
    payload += "\"state_class\":" + jsonString(stateClass) + ",";
  if (unit.length() > 0)
    payload += "\"unit_of_measurement\":" + jsonString(unit) + ",";
  payload += deviceJson(settings);
  payload += "}";
  return mqttPublish(client, topic, payload, true);
}

bool publishHomeAssistantDiscovery(WiFiClient &client, const RuntimeSettings &settings)
{
  bool ok = true;
  ok &= publishDiscoverySensor(client, settings, "temperature", "Temperatur", "temperature", "measurement", "°C",
                               "{{ value_json.temperature_c }}");
  if (sensorSupportsHumidity())
  {
    ok &= publishDiscoverySensor(client, settings, "humidity", "Luftfeuchte", "humidity", "measurement", "%",
                                 "{{ value_json.humidity_percent }}");
    ok &= publishDiscoverySensor(client, settings, "dew_point", "Taupunkt", "temperature", "measurement", "°C",
                                 "{{ value_json.dew_point_c }}");
  }
  else
  {
    ok &= mqttPublish(client, String("homeassistant/sensor/") + settings.mqttClientId + "_humidity/config", "", true);
    ok &= mqttPublish(client, String("homeassistant/sensor/") + settings.mqttClientId + "_dew_point/config", "", true);
  }
  ok &= publishDiscoverySensor(client, settings, "battery_percent", "Akku", "battery", "measurement", "%",
                               "{{ value_json.battery_percent }}");
  ok &= publishDiscoverySensor(client, settings, "battery_voltage", "Akkuspannung", "voltage", "measurement", "V",
                               "{{ value_json.battery_voltage }}");
  ok &= publishDiscoverySensor(client, settings, "rssi", "WLAN Signal", "signal_strength", "measurement", "dBm",
                               "{{ value_json.rssi }}");
  ok &= publishDiscoverySensor(client, settings, "awake_time", "Wachzeit", "duration", "measurement", "s",
                               "{{ value_json.awake_seconds }}");
  return ok;
}

String measurementPayload(const RuntimeSettings &settings, uint32_t awakeMs)
{
  bool connected = WiFi.status() == WL_CONNECTED;
  float rssi = !isnan(averagedRssiDbm) ? averagedRssiDbm : (connected ? static_cast<float>(WiFi.RSSI()) : NAN);
  String payload;
  payload.reserve(700);
  payload += "{";
  payload += "\"temperature_c\":" + jsonNumber(temperatureC, 2) + ",";
  payload += "\"temperature_f\":" + jsonNumber((temperatureC * 9.0f / 5.0f) + 32.0f, 2) + ",";
  payload += "\"humidity_percent\":" + jsonNumber(humidityPercent, 2) + ",";
  payload += "\"dew_point_c\":" + jsonNumber(dewPointC, 2) + ",";
  payload += "\"battery_voltage\":" + jsonNumber(batteryVoltage, 3) + ",";
  payload += "\"battery_percent\":" + jsonNumber(batteryPercent, 1) + ",";
  payload += "\"battery_state\":" + jsonString(batteryState()) + ",";
  payload += "\"rssi\":" + jsonNumber(rssi, 1) + ",";
  payload += "\"ip\":" + jsonString(connected ? WiFi.localIP().toString() : "") + ",";
  payload += "\"interval_seconds\":" + String(settings.intervalSec) + ",";
  payload += "\"awake_ms\":" + (awakeMs > 0 ? String(awakeMs) : "null") + ",";
  payload += "\"awake_seconds\":" + (awakeMs > 0 ? jsonNumber(static_cast<float>(awakeMs) / 1000.0f, 2) : "null") + ",";
  payload += "\"firmware_version\":" + jsonString(FIRMWARE_VERSION) + ",";
  payload += "\"measurement_samples\":" + String(averagedSensorSamples) + ",";
  payload += "\"battery_samples\":" + String(averagedBatterySamples) + ",";
  payload += "\"battery_raw_voltage\":" + jsonNumber(batteryRawVoltage, 3) + ",";
  payload += "\"device\":" + jsonString(hostName) + ",";
  payload += "\"sensor_model\":" + jsonString(sensorModelName()) + ",";
  payload += "\"sensor_address\":" + jsonString(sensorAddressHex());
  payload += "}";
  return payload;
}

bool publishMeasurements(const RuntimeSettings &settings, uint32_t awakeStartMs = 0)
{
  WiFiClient client;
  if (!mqttConnect(client, settings))
  {
    debugLog("MQTT-Verbindung fehlgeschlagen");
    client.stop();
    return false;
  }

  bool ok = true;
  if (settings.haDiscovery)
  {
    ok &= publishHomeAssistantDiscovery(client, settings);
  }

  ok &= mqttPublish(client, settings.mqttTopic + "/temperature", jsonNumber(temperatureC, 2), settings.mqttRetain);
  if (sensorSupportsHumidity())
  {
    ok &= mqttPublish(client, settings.mqttTopic + "/humidity", jsonNumber(humidityPercent, 2), settings.mqttRetain);
  }
  ok &= mqttPublish(client, settings.mqttTopic + "/battery_percent", jsonNumber(batteryPercent, 1), settings.mqttRetain);
  ok &= mqttPublish(client, settings.mqttTopic + "/battery_voltage", jsonNumber(batteryVoltage, 3), settings.mqttRetain);
  uint32_t awakeMs = awakeStartMs > 0 ? millis() - awakeStartMs : 0;
  String payload = measurementPayload(settings, awakeMs);
  ok &= mqttPublish(client, mqttStateTopic(settings), payload, settings.mqttRetain);
  mqttDisconnect(client);
  debugLog(ok ? "MQTT-Übertragung vom Broker bestätigt"
              : "MQTT-Übertragung nicht vollständig vom Broker bestätigt");
  return ok;
}

bool ensureStationConnectedBlocking(uint32_t timeoutMs)
{
  if (WiFi.status() == WL_CONNECTED)
    return true;
  if (savedSsid.length() == 0)
    return false;

  WiFi.mode(WIFI_AP_STA);
  applyWifiTxPower();
  WiFi.setHostname(hostName.c_str());
  WiFi.begin(savedSsid.c_str(), savedPassword.c_str());

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs)
  {
    delay(250);
    dnsServer.processNextRequest();
    server.handleClient();
  }

  return WiFi.status() == WL_CONNECTED;
}

bool connectStationForLowPower(uint32_t timeoutMs)
{
  if (savedSsid.length() == 0)
    return false;

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(false);
  applyWifiTxPower();
  WiFi.setHostname(hostName.c_str());
  WiFi.begin(savedSsid.c_str(), savedPassword.c_str());

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs)
  {
    updateStatusLed();
    delay(150);
  }

  return WiFi.status() == WL_CONNECTED;
}

void enterDeepSleep(uint32_t intervalSec)
{
  intervalSec = static_cast<uint32_t>(clampFloat(intervalSec, MIN_MEASUREMENT_INTERVAL_SEC, MAX_MEASUREMENT_INTERVAL_SEC));
  debugLog("Deep-Sleep für " + String(intervalSec) + " Sekunden");

  stopStatusLed();
  MDNS.end();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  btStop();
  delay(100);
  esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(intervalSec) * 1000000ULL);
  Serial.flush();
  esp_deep_sleep_start();
}

void enterIdleSleep()
{
  debugLog("Inaktivitätszeit erreicht. Gerät wechselt in den Bereitschaftsschlaf.");
  stopStatusLed();
  server.stop();
  dnsServer.stop();
  MDNS.end();
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  btStop();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  Serial.flush();
  delay(100);
  esp_deep_sleep_start();
}

void updateIdleSleep()
{
  if (idleSleepMinutes == 0 || lowPowerCycleScheduled || otaShouldRestart || lastActivityMs == 0)
    return;

  if (WiFi.softAPgetStationNum() > 0)
  {
    markActivity();
    return;
  }

  uint32_t timeoutMs = idleSleepMinutes * 60UL * 1000UL;
  if (millis() - lastActivityMs >= timeoutMs)
  {
    enterIdleSleep();
  }
}

bool performLowPowerCycle()
{
  uint32_t cycleStartedAt = millis();
  measurementLedMode = true;
  stopStatusLed();
  averagedRssiDbm = NAN;
  RuntimeSettings settings = loadRuntimeSettings();
  String message;
  if (!settings.lowPowerEnabled || !settingsReadyForLowPower(settings, message))
  {
    debugLog("Batteriebetrieb nicht bereit: " + message);
    measurementLedMode = false;
    return false;
  }

  if (mdnsStarted)
  {
    MDNS.end();
    mdnsStarted = false;
  }
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  delay(MEASUREMENT_SETTLE_MS);

  collectAveragedMeasurements();

  bool wifiOk = connectStationForLowPower(WIFI_CONNECT_TIMEOUT_MS);
  bool mqttOk = false;
  if (wifiOk)
  {
    collectAveragedRssi();
    showStatusLed();
    for (uint8_t attempt = 0; attempt < 2 && !mqttOk; attempt++)
    {
      mqttOk = publishMeasurements(settings, cycleStartedAt);
      if (!mqttOk && attempt == 0)
        delay(250);
    }
  }
  else
  {
    debugLog("WLAN-Verbindung im Messzyklus fehlgeschlagen");
  }

  debugLog(String("Messzyklus: ") + (wifiOk && mqttOk ? "erfolgreich" : "fehlgeschlagen"));
  enterDeepSleep(settings.intervalSec);
  return true;
}

void sendJson(uint16_t status, const String &json)
{
  markActivity();
  server.sendHeader("Cache-Control", "no-store");
  server.send(status, "application/json", json);
}

void redirectToPortal()
{
  markActivity();
  String location = "http://" + WiFi.softAPIP().toString() + "/";
  server.sendHeader("Location", location, true);
  server.send(302, "text/plain", "");
}

void handleRoot()
{
  markActivity();
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", setupComplete ? INDEX_HTML : SETUP_HTML);
}

void handleStatus()
{
  updateSensor(true);
  updateBattery(false);

  bool connected = WiFi.status() == WL_CONNECTED;
  String stationIp = connected ? WiFi.localIP().toString() : "";
  String stationSsid = connected ? WiFi.SSID() : savedSsid;
  int32_t rssi = connected ? WiFi.RSSI() : 0;

  String json;
  json.reserve(1400);
  json += "{";
  json += "\"device\":{";
  json += "\"name\":" + jsonString(deviceDisplayName) + ",";
  json += "\"id\":" + jsonString(fullChipId()) + ",";
  json += "\"shortId\":" + jsonString(chipSuffix()) + ",";
  json += "\"hostname\":" + jsonString(hostName) + ",";
  json += "\"mdnsName\":" + jsonString(mdnsHostName) + ",";
  json += "\"mdnsUrl\":" + jsonString("http://" + mdnsHostName + ".local") + ",";
  json += "\"mdnsStarted\":" + jsonBool(mdnsStarted) + ",";
  json += "\"setupComplete\":" + jsonBool(setupComplete) + ",";
  json += "\"macAddress\":" + jsonString(WiFi.macAddress()) + ",";
  json += "\"chipModel\":" + jsonString(ESP.getChipModel()) + ",";
  json += "\"cpuFreqMHz\":" + String(ESP.getCpuFreqMHz()) + ",";
  json += "\"heapSize\":" + String(ESP.getHeapSize()) + ",";
  json += "\"freeHeap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"minFreeHeap\":" + String(ESP.getMinFreeHeap()) + ",";
  json += "\"flashChipSize\":" + String(ESP.getFlashChipSize()) + ",";
  json += "\"sketchSize\":" + String(ESP.getSketchSize()) + ",";
  json += "\"freeSketchSpace\":" + String(ESP.getFreeSketchSpace()) + ",";
  json += "\"version\":" + jsonString(FIRMWARE_VERSION) + ",";
  json += "\"build\":" + jsonString(String(__DATE__) + " " + __TIME__) + ",";
  json += "\"uptimeSeconds\":" + String(millis() / 1000);
  json += "},";
  json += "\"sensor\":{";
  json += "\"ok\":" + jsonBool(sensorAvailable && sensorMessage == "ok") + ",";
  json += "\"message\":" + jsonString(sensorMessage) + ",";
  json += "\"type\":" + jsonString(sensorType) + ",";
  json += "\"model\":" + jsonString(sensorModelName()) + ",";
  json += "\"address\":" + String(sensorI2cAddress) + ",";
  json += "\"addressHex\":" + jsonString(sensorAddressHex()) + ",";
  json += "\"supportsHumidity\":" + jsonBool(sensorSupportsHumidity()) + ",";
  json += "\"temperatureC\":" + jsonNumber(temperatureC, 2) + ",";
  json += "\"temperatureF\":" + jsonNumber((temperatureC * 9.0f / 5.0f) + 32.0f, 2) + ",";
  json += "\"humidity\":" + jsonNumber(humidityPercent, 2) + ",";
  json += "\"dewPointC\":" + jsonNumber(dewPointC, 2);
  json += "},";
  json += "\"battery\":{";
  json += "\"voltage\":" + jsonNumber(batteryVoltage, 3) + ",";
  json += "\"rawVoltage\":" + jsonNumber(batteryRawVoltage, 3) + ",";
  json += "\"percent\":" + jsonNumber(batteryPercent, 1) + ",";
  json += "\"state\":" + jsonString(batteryState()) + ",";
  json += "\"calibrationFactor\":" + jsonNumber(batteryCalibrationFactor, 5) + ",";
  json += "\"fullVoltage\":" + jsonNumber(batteryFullVoltage, 3) + ",";
  json += "\"adcPin\":" + String(VBATPIN);
  json += "},";
  json += "\"wifi\":{";
  json += "\"stationConnected\":" + jsonBool(connected) + ",";
  json += "\"stationStatus\":" + jsonString(wifiStatusText(WiFi.status())) + ",";
  json += "\"stationSsid\":" + jsonString(stationSsid) + ",";
  json += "\"stationIp\":" + jsonString(stationIp) + ",";
  json += "\"rssi\":";
  json += connected ? String(rssi) : "null";
  json += ",";
  json += "\"txPowerDbm\":" + jsonNumber(wifiTxPowerDbm(wifiTxPowerValue), 1) + ",";
  json += "\"apSsid\":" + jsonString(apSsid) + ",";
  json += "\"apIp\":" + jsonString(WiFi.softAPIP().toString()) + ",";
  json += "\"apClients\":" + String(WiFi.softAPgetStationNum());
  json += "}";
  json += "}";

  sendJson(200, json);
}

void handleDebugLog()
{
  if (!requireAdminPassword())
    return;
  markActivity();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain; charset=utf-8", String(debugLogBuffer));
}

void handleDebugClear()
{
  if (!requireAdminPassword())
    return;
  debugLogLength = 0;
  debugLogBuffer[0] = '\0';
  sendJson(200, "{\"ok\":true,\"message\":\"Debug-Protokoll gelöscht\"}");
}

bool wifiScanIsRunning()
{
  return wifiScanState == WifiScanState::FastRunning || wifiScanState == WifiScanState::DeepRunning;
}

void cancelWifiScan()
{
  bool wasRunning = wifiScanIsRunning();
  if (wasRunning)
    esp_wifi_scan_stop();
  WiFi.scanDelete();
  wifiScanCache = "";
  wifiScanCacheAt = 0;
  wifiScanState = WifiScanState::Idle;
  if (wasRunning)
    debugLog("Laufende WLAN-Suche beendet");
}

bool startWifiScan(bool deep)
{
  cancelWifiScan();
  if (wifiRadioRecoveryNeeded)
  {
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(false);
    applyWifiTxPower();
    delay(WIFI_SCAN_RADIO_RECOVERY_MS);
    wifiRadioRecoveryNeeded = false;
    debugLog("WLAN-Funk für erneute Suche zurückgesetzt");
  }

  int16_t result = WiFi.scanNetworks(
      true,
      true,
      deep,
      deep ? WIFI_SCAN_DEEP_MS_PER_CHANNEL : WIFI_SCAN_FAST_MS_PER_CHANNEL);

  if (result == WIFI_SCAN_FAILED)
  {
    wifiRadioRecoveryNeeded = true;
    wifiScanState = WifiScanState::Failed;
    debugLog(String("WLAN-Suche konnte nicht gestartet werden: ") + (deep ? "gründlich" : "schnell"));
    return false;
  }

  wifiScanState = deep ? WifiScanState::DeepRunning : WifiScanState::FastRunning;
  debugLog(String("WLAN-Suche gestartet: ") + (deep ? "Durchlauf 2/2, gründlich" : "Durchlauf 1/2, schnell"));
  return true;
}

void cacheWifiScanResults(int16_t networkCount)
{
  String json;
  json.reserve(288 + (networkCount > 0 ? networkCount * 96 : 0));
  json += "{\"ok\":true,\"scanning\":false,\"networks\":[";
  for (int i = 0; i < networkCount; i++)
  {
    if (i > 0)
      json += ",";
    wifi_auth_mode_t authMode = WiFi.encryptionType(i);
    json += "{";
    json += "\"ssid\":" + jsonString(WiFi.SSID(i)) + ",";
    json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
    json += "\"channel\":" + String(WiFi.channel(i)) + ",";
    json += "\"secure\":" + jsonBool(authMode != WIFI_AUTH_OPEN) + ",";
    json += "\"auth\":" + jsonString(authModeText(authMode)) + ",";
    json += "\"hidden\":" + jsonBool(WiFi.SSID(i).length() == 0);
    json += "}";
  }
  json += "]}";
  WiFi.scanDelete();
  wifiScanCache = json;
  wifiScanCacheAt = millis();
  wifiScanState = WifiScanState::Ready;
  debugLog("WLAN-Suche abgeschlossen: " + String(networkCount) + " Netzwerke");
}

void handleWifiScan()
{
  if (wifiCredentialTestActive())
  {
    sendJson(409, "{\"ok\":false,\"scanning\":false,\"message\":\"WLAN-Verbindungstest läuft\"}");
    return;
  }

  bool refresh = server.hasArg("refresh") && server.arg("refresh") == "1";
  uint32_t now = millis();
  if (wifiScanCache.length() > 0 && now - wifiScanCacheAt > WIFI_SCAN_CACHE_MS)
  {
    wifiScanCache = "";
    if (wifiScanState == WifiScanState::Ready)
      wifiScanState = WifiScanState::Idle;
  }

  if (refresh && wifiScanState == WifiScanState::Ready &&
      now - wifiScanCacheAt < WIFI_SCAN_REFRESH_GUARD_MS)
  {
    sendJson(200, wifiScanCache);
    return;
  }

  if (refresh && !wifiScanIsRunning())
  {
    wifiScanCache = "";
    wifiScanState = WifiScanState::Idle;
    wifiScanRecoveryAttempts = 0;
  }

  if (wifiScanState == WifiScanState::Ready && wifiScanCache.length() > 0)
  {
    sendJson(200, wifiScanCache);
    return;
  }

  if (wifiScanState == WifiScanState::Idle)
  {
    if (!startWifiScan(false))
    {
      sendJson(503, "{\"ok\":false,\"scanning\":false,\"message\":\"WLAN-Suche konnte nicht gestartet werden\"}");
      return;
    }
    sendJson(202, "{\"ok\":true,\"scanning\":true,\"networks\":[]}");
    return;
  }

  if (wifiScanState == WifiScanState::Failed)
  {
    if (wifiScanRecoveryAttempts < 2)
    {
      wifiScanRecoveryAttempts++;
      wifiRadioRecoveryNeeded = true;
      if (startWifiScan(false))
      {
        debugLog("WLAN-Suche wird nach Fehler automatisch wiederholt");
        sendJson(202, "{\"ok\":true,\"scanning\":true,\"networks\":[]}");
        return;
      }
    }
    sendJson(503, "{\"ok\":false,\"scanning\":false,\"message\":\"WLAN-Suche ist fehlgeschlagen. Neuer Versuch möglich.\"}");
    return;
  }

  bool deep = wifiScanState == WifiScanState::DeepRunning;
  int16_t result = WiFi.scanComplete();
  if (result == WIFI_SCAN_RUNNING)
  {
    sendJson(202, "{\"ok\":true,\"scanning\":true,\"networks\":[]}");
    return;
  }

  if (result == WIFI_SCAN_FAILED)
  {
    if (!deep && startWifiScan(true))
    {
      sendJson(202, "{\"ok\":true,\"scanning\":true,\"networks\":[]}");
      return;
    }
    wifiRadioRecoveryNeeded = true;
    wifiScanState = WifiScanState::Failed;
    sendJson(503, "{\"ok\":false,\"scanning\":false,\"message\":\"WLAN-Suche ist fehlgeschlagen\"}");
    return;
  }

  if (result == 0 && !deep)
  {
    debugLog("WLAN-Suche Durchlauf 1/2 ohne Treffer");
    if (startWifiScan(true))
    {
      sendJson(202, "{\"ok\":true,\"scanning\":true,\"networks\":[]}");
      return;
    }
    sendJson(503, "{\"ok\":false,\"scanning\":false,\"message\":\"Gründliche WLAN-Suche konnte nicht gestartet werden\"}");
    return;
  }

  if (result == 0 && deep && wifiScanRecoveryAttempts < 1)
  {
    wifiScanRecoveryAttempts++;
    wifiRadioRecoveryNeeded = true;
    debugLog("WLAN-Suche auch im gründlichen Durchlauf leer; Funk wird einmal neu initialisiert");
    if (startWifiScan(false))
    {
      sendJson(202, "{\"ok\":true,\"scanning\":true,\"networks\":[]}");
      return;
    }
  }

  wifiScanRecoveryAttempts = 0;
  cacheWifiScanResults(result);
  sendJson(200, wifiScanCache);
}

void handleWifiConnect()
{
  if (!requireAdminPassword())
    return;
  if (!server.hasArg("ssid"))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"SSID fehlt\"}");
    return;
  }

  String ssid = server.arg("ssid");
  String password = server.hasArg("password") ? server.arg("password") : "";
  ssid.trim();

  if (ssid.length() == 0 || ssid.length() > 32)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"SSID ist ungültig\"}");
    return;
  }

  if (password.length() > 64)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Passwort ist zu lang\"}");
    return;
  }

  if (wifiCredentialTestActive())
  {
    if (wifiCredentialTestPurpose == WifiCredentialTestPurpose::Settings &&
        pendingWifiSsid == ssid && pendingWifiPassword == password)
    {
      sendJson(202, "{\"ok\":true,\"testing\":true,\"message\":\"WLAN-Verbindung wird bereits geprüft\"}");
      return;
    }
    sendJson(409, "{\"ok\":false,\"message\":\"Ein anderer WLAN-Verbindungstest läuft bereits\"}");
    return;
  }

  pendingWifiSsid = ssid;
  pendingWifiPassword = password;
  pendingDeviceName = "";
  pendingLocalName = "";
  pendingAdminPassword = "";
  pendingSensorType = "";
  beginWifiCredentialTest(WifiCredentialTestPurpose::Settings, WIFI_SETTINGS_CONNECT_GRACE_MS);

  String json = "{\"ok\":true,\"testing\":true,\"message\":\"WLAN-Verbindung wird geprüft\",\"ssid\":" + jsonString(ssid) + "}";
  sendJson(202, json);
}

void handleWifiForget()
{
  if (!requireAdminPassword())
    return;
  if (wifiCredentialTestActive())
  {
    sendJson(409, "{\"ok\":false,\"message\":\"Warte zuerst den laufenden WLAN-Test ab\"}");
    return;
  }
  preferences.remove("ssid");
  preferences.remove("password");
  savedSsid = "";
  savedPassword = "";
  WiFi.disconnect(false, false);
  sendJson(200, "{\"ok\":true,\"message\":\"WLAN entfernt\"}");
}

void handleWifiConnectionStatus()
{
  if (setupComplete && !requireAdminPassword())
    return;

  String json;
  json.reserve(360);
  json += "{";
  json += "\"ok\":true,";
  json += "\"state\":" + jsonString(wifiCredentialTestStateText()) + ",";
  json += "\"testing\":" + jsonBool(wifiCredentialTestActive()) + ",";
  json += "\"message\":" + jsonString(wifiCredentialTestMessage) + ",";
  json += "\"ssid\":" + jsonString(pendingWifiSsid) + ",";
  json += "\"wifiStatus\":" + jsonString(wifiStatusText(WiFi.status())) + ",";
  json += "\"setupComplete\":" + jsonBool(setupComplete) + ",";
  json += "\"mdnsUrl\":" + jsonString("http://" + mdnsHostName + ".local");
  json += "}";
  sendJson(200, json);
}

void handleSetupStatus()
{
  String json;
  json.reserve(420);
  json += "{";
  json += "\"complete\":" + jsonBool(setupComplete) + ",";
  json += "\"deviceName\":" + jsonString(deviceDisplayName) + ",";
  json += "\"localName\":" + jsonString(mdnsHostName) + ",";
  json += "\"mdnsUrl\":" + jsonString("http://" + mdnsHostName + ".local") + ",";
  json += "\"apSsid\":" + jsonString(apSsid) + ",";
  json += "\"apPassword\":" + jsonString(AP_PASSWORD) + ",";
  json += "\"sensorType\":" + jsonString(sensorType) + ",";
  json += "\"sensorModel\":" + jsonString(sensorModelName()) + ",";
  json += "\"sensorAddress\":" + String(sensorI2cAddress) + ",";
  json += "\"sensorAddressHex\":" + jsonString(sensorAddressHex()) + ",";
  json += "\"chipId\":" + jsonString(fullChipId()) + ",";
  json += "\"shortId\":" + jsonString(chipSuffix());
  json += "}";
  sendJson(200, json);
}

void handleSetupComplete()
{
  if (setupComplete && !requireAdminPassword())
    return;

  debugLog("Setup-Abschluss wurde angefordert");
  String ssid = server.hasArg("ssid") ? server.arg("ssid") : "";
  String wifiPassword = server.hasArg("password") ? server.arg("password") : "";
  String requestedDeviceName = server.hasArg("deviceName") ? server.arg("deviceName") : "";
  String requestedLocalName = server.hasArg("localName") ? server.arg("localName") : "";
  String requestedAdminPassword = server.hasArg("newAdminPassword") ? server.arg("newAdminPassword") : "";
  String requestedSensorType = server.hasArg("sensorType") ? server.arg("sensorType") : sensorType;
  String requestedSensorAddress = server.hasArg("sensorAddress") ? server.arg("sensorAddress") : sensorAddressHex();

  ssid.trim();
  requestedDeviceName.trim();
  requestedLocalName = normalizeLocalName(requestedLocalName);
  requestedSensorType.toLowerCase();
  uint8_t parsedSensorAddress = 0;

  if (ssid.length() == 0 || ssid.length() > 32)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"WLAN-SSID fehlt oder ist ungültig\"}");
    return;
  }
  if (wifiPassword.length() > 64)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"WLAN Passwort ist zu lang\"}");
    return;
  }
  if (requestedDeviceName.length() == 0 || requestedDeviceName.length() > 40)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Gerätename ist ungültig\"}");
    return;
  }
  if (!localNameIsValid(requestedLocalName))
  {
    sendJson(400, "{\"ok\":false,\"message\":\".local-Adresse ist ungültig\"}");
    return;
  }
  if (requestedAdminPassword.length() < 6 || requestedAdminPassword.length() > 64)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Loginpasswort muss 6 bis 64 Zeichen haben\"}");
    return;
  }
  if (requestedSensorType != "sht45" && requestedSensorType != "lm75")
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Sensortyp ist ungültig\"}");
    return;
  }
  if (!parseI2cAddress(requestedSensorAddress, parsedSensorAddress))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"I²C-Adresse ist ungültig\"}");
    return;
  }

  if (wifiCredentialTestActive())
  {
    bool sameRequest = wifiCredentialTestPurpose == WifiCredentialTestPurpose::Setup &&
                       pendingWifiSsid == ssid &&
                       pendingWifiPassword == wifiPassword &&
                       pendingDeviceName == requestedDeviceName &&
                       pendingLocalName == requestedLocalName &&
                       pendingAdminPassword == requestedAdminPassword &&
                       pendingSensorType == requestedSensorType &&
                       pendingSensorAddress == parsedSensorAddress;
    if (sameRequest)
    {
      sendJson(202, "{\"ok\":true,\"testing\":true,\"message\":\"WLAN-Verbindung wird bereits geprüft\"}");
      return;
    }
    sendJson(409, "{\"ok\":false,\"message\":\"Ein anderer WLAN-Verbindungstest läuft bereits\"}");
    return;
  }

  pendingWifiSsid = ssid;
  pendingWifiPassword = wifiPassword;
  pendingDeviceName = requestedDeviceName;
  pendingLocalName = requestedLocalName;
  pendingAdminPassword = requestedAdminPassword;
  pendingSensorType = requestedSensorType;
  pendingSensorAddress = parsedSensorAddress;
  beginWifiCredentialTest(WifiCredentialTestPurpose::Setup, SETUP_CONNECT_GRACE_MS);

  sendJson(202, "{\"ok\":true,\"testing\":true,\"message\":\"WLAN-Zugangsdaten werden geprüft\"}");
}

void handleGetSettings()
{
  RuntimeSettings settings = loadRuntimeSettings();
  String readyMessage;
  bool ready = settingsReadyForLowPower(settings, readyMessage);

  String json;
  json.reserve(900);
  json += "{";
  json += "\"mqtt\":{";
  json += "\"host\":" + jsonString(settings.mqttHost) + ",";
  json += "\"port\":" + String(settings.mqttPort) + ",";
  json += "\"user\":" + jsonString(settings.mqttUser) + ",";
  json += "\"topic\":" + jsonString(settings.mqttTopic) + ",";
  json += "\"clientId\":" + jsonString(settings.mqttClientId) + ",";
  json += "\"retain\":" + jsonBool(settings.mqttRetain) + ",";
  json += "\"haDiscovery\":" + jsonBool(settings.haDiscovery);
  json += "},";
  json += "\"power\":{";
  json += "\"intervalSec\":" + String(settings.intervalSec) + ",";
  json += "\"lowPowerEnabled\":" + jsonBool(settings.lowPowerEnabled) + ",";
  json += "\"ready\":" + jsonBool(ready) + ",";
  json += "\"readyMessage\":" + jsonString(readyMessage) + ",";

  json += "\"estimatedDays\":" + jsonNumber(estimateBatteryDays(settings), 1) + ",";
  json += "\"batteryCapacityMah\":" + jsonNumber(settings.batteryCapacityMah, 0) + ",";
  json += "\"batteryUsablePercent\":" + jsonNumber(settings.batteryUsablePercent, 0) + ",";
  json += "\"usableCapacityMah\":" + jsonNumber(usableBatteryCapacityMah(settings), 0) + ",";
  json += "\"estimatedAverageCurrentMa\":" + jsonNumber(estimatedAverageCurrentMa(settings), 2) + ",";
  json += "\"estimatedActiveCurrentMa\":" + jsonNumber(settings.estimatedActiveCurrentMa, 1) + ",";
  json += "\"estimatedActiveSeconds\":" + jsonNumber(settings.estimatedActiveSeconds, 1) + ",";
  json += "\"estimatedSleepCurrentMa\":" + jsonNumber(settings.estimatedSleepCurrentMa, 2);
  json += "}";
  json += "}";
  sendJson(200, json);
}

void handleGetHardwareSettings()
{
  String json;
  json.reserve(560);
  json += "{";
  json += "\"sensorType\":" + jsonString(sensorType) + ",";
  json += "\"sensorModel\":" + jsonString(sensorModelName()) + ",";
  json += "\"sensorAddress\":" + String(sensorI2cAddress) + ",";
  json += "\"sensorAddressHex\":" + jsonString(sensorAddressHex()) + ",";
  json += "\"sensorAvailable\":" + jsonBool(sensorAvailable) + ",";
  json += "\"sensorMessage\":" + jsonString(sensorMessage) + ",";
  json += "\"supportsHumidity\":" + jsonBool(sensorSupportsHumidity()) + ",";
  json += "\"wifiTxPower\":" + String(wifiTxPowerValue) + ",";
  json += "\"wifiTxPowerDbm\":" + jsonNumber(wifiTxPowerDbm(wifiTxPowerValue), 1) + ",";
  json += "\"idleSleepMinutes\":" + String(idleSleepMinutes) + ",";
  json += "\"statusLedEnabled\":" + jsonBool(statusLedEnabled) + ",";
  json += "\"statusLedDurationSeconds\":" + String(statusLedDurationSeconds);
  json += "}";
  sendJson(200, json);
}

void handleI2cScan()
{
  if (!requireAdminPassword())
    return;

  String devices;
  uint8_t found = 0;

  for (uint8_t pass = 0; pass < 2; pass++)
  {
    devices = "";
    found = 0;

    for (uint8_t address = 0x08; address <= 0x77; address++)
    {
      Wire.beginTransmission(address);
      uint8_t error = Wire.endTransmission();
      if (error == 0)
      {
        if (found > 0)
          devices += ",";
        devices += "{";
        devices += "\"address\":" + String(address) + ",";
        devices += "\"hex\":" + jsonString(i2cAddressHex(address)) + ",";
        devices += "\"selected\":" + jsonBool(address == sensorI2cAddress);
        devices += "}";
        found++;
      }
      delay(2);
    }

    if (found > 0 || pass == 1)
      break;

    recoverI2cBus(false);
  }

  debugLog("I2C-Scan abgeschlossen: " + String(found) + " Gerät(e) gefunden");

  String json;
  json.reserve(220 + devices.length());
  json += "{";
  json += "\"ok\":true,";
  json += "\"count\":" + String(found) + ",";
  json += "\"activeAddress\":" + jsonString(sensorAddressHex()) + ",";
  json += "\"devices\":[" + devices + "]";
  json += "}";
  sendJson(200, json);
}

void handleSaveHardwareSettings()
{
  if (!requireAdminPassword())
    return;

  String requestedSensorType = server.hasArg("sensorType") ? server.arg("sensorType") : sensorType;
  String requestedSensorAddress = server.hasArg("sensorAddress") ? server.arg("sensorAddress") : sensorAddressHex();
  int32_t requestedTxPower = server.hasArg("wifiTxPower") ? server.arg("wifiTxPower").toInt() : wifiTxPowerValue;
  uint32_t requestedIdleSleepMinutes =
      server.hasArg("idleSleepMinutes") ? server.arg("idleSleepMinutes").toInt() : idleSleepMinutes;
  bool requestedStatusLedEnabled =
      server.hasArg("statusLedEnabled") ? server.arg("statusLedEnabled") == "1" : statusLedEnabled;
  uint32_t requestedStatusLedDuration = server.hasArg("statusLedDurationSeconds")
                                            ? server.arg("statusLedDurationSeconds").toInt()
                                            : statusLedDurationSeconds;
  requestedSensorType.toLowerCase();

  uint8_t parsedAddress = 0;
  if (requestedSensorType != "sht45" && requestedSensorType != "lm75")
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Sensortyp ist ungültig\"}");
    return;
  }
  if (!parseI2cAddress(requestedSensorAddress, parsedAddress))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"I²C-Adresse muss zwischen 0x08 und 0x77 liegen\"}");
    return;
  }
  if (!wifiTxPowerIsValid(requestedTxPower))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"WLAN-Sendeleistung ist ungültig\"}");
    return;
  }
  if (requestedIdleSleepMinutes > MAX_IDLE_SLEEP_MINUTES)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Bereitschaftszeit ist ungültig\"}");
    return;
  }
  if (requestedStatusLedDuration < 1 || requestedStatusLedDuration > MAX_STATUS_LED_DURATION_SECONDS)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"LED-Leuchtdauer ist ungültig\"}");
    return;
  }

  sensorType = requestedSensorType;
  sensorI2cAddress = parsedAddress;
  wifiTxPowerValue = requestedTxPower;
  idleSleepMinutes = requestedIdleSleepMinutes;
  statusLedEnabled = requestedStatusLedEnabled;
  statusLedDurationSeconds = requestedStatusLedDuration;
  preferences.putString("sensorType", sensorType);
  preferences.putUInt("sensorAddr", sensorI2cAddress);
  preferences.putInt("wifiPower", wifiTxPowerValue);
  preferences.putUInt("idleSleepMin", idleSleepMinutes);
  preferences.putBool("statusLed", statusLedEnabled);
  preferences.putUInt("ledDuration", statusLedDurationSeconds);

  applyWifiTxPower();
  if (!statusLedEnabled)
    stopStatusLed();
  sensorAvailable = false;
  lastSensorRead = 0;
  updateSensor(true);
  debugLog("Hardwareprofil gespeichert: " + sensorModelName() + " bei " + sensorAddressHex() +
           ", WLAN " + String(wifiTxPowerDbm(wifiTxPowerValue), 1) + " dBm");

  String json;
  json.reserve(240);
  json += "{";
  json += "\"ok\":true,";
  json += "\"message\":\"Geräteeinstellungen gespeichert\",";
  json += "\"sensorAvailable\":" + jsonBool(sensorAvailable) + ",";
  json += "\"sensorMessage\":" + jsonString(sensorMessage);
  json += "}";
  sendJson(200, json);
}

void handleStatusLedTest()
{
  if (!requireAdminPassword())
    return;
  uint32_t duration = server.hasArg("statusLedDurationSeconds")
                          ? server.arg("statusLedDurationSeconds").toInt()
                          : statusLedDurationSeconds;
  if (duration < 1 || duration > MAX_STATUS_LED_DURATION_SECONDS)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"LED-Leuchtdauer ist ungültig\"}");
    return;
  }
  showStatusLed(duration, true);
  sendJson(200, "{\"ok\":true,\"message\":\"Status-LED wird kurz eingeschaltet\"}");
}

void handleSaveSettings()
{
  if (!requireAdminPassword())
    return;

  RuntimeSettings currentSettings = loadRuntimeSettings();
  String mqttHost = server.hasArg("mqttHost") ? server.arg("mqttHost") : "";
  String mqttUser = server.hasArg("mqttUser") ? server.arg("mqttUser") : "";
  String mqttTopic = server.hasArg("mqttTopic") ? server.arg("mqttTopic") : "";
  String mqttClient = server.hasArg("mqttClient") ? server.arg("mqttClient") : "";
  String mqttPassword = server.hasArg("mqttPassword") ? server.arg("mqttPassword") : "";
  mqttHost.trim();
  mqttUser.trim();
  mqttTopic.trim();
  mqttClient.trim();

  long mqttPort = server.hasArg("mqttPort") ? server.arg("mqttPort").toInt() : DEFAULT_MQTT_PORT;
  long intervalSec = server.hasArg("intervalSec") ? server.arg("intervalSec").toInt() : DEFAULT_MEASUREMENT_INTERVAL_SEC;
  bool clearPassword = server.hasArg("mqttPasswordClear") && server.arg("mqttPasswordClear") == "1";
  bool mqttRetain = server.hasArg("mqttRetain") && server.arg("mqttRetain") == "1";
  bool haDiscovery = server.hasArg("haDiscovery") && server.arg("haDiscovery") == "1";
  float batteryCapacityMah = currentSettings.batteryCapacityMah;
  float batteryUsablePercent = currentSettings.batteryUsablePercent;
  float estimatedActiveCurrentMa = currentSettings.estimatedActiveCurrentMa;
  float estimatedActiveSeconds = currentSettings.estimatedActiveSeconds;
  float estimatedSleepCurrentMa = currentSettings.estimatedSleepCurrentMa;

  if (server.hasArg("batteryCapacityMah") && !parseFloatArg("batteryCapacityMah", batteryCapacityMah))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Akkukapazität ist ungültig\"}");
    return;
  }
  if (server.hasArg("batteryUsablePercent") && !parseFloatArg("batteryUsablePercent", batteryUsablePercent))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Nutzbare Akkukapazität ist ungültig\"}");
    return;
  }
  if (server.hasArg("estimatedActiveCurrentMa") && !parseFloatArg("estimatedActiveCurrentMa", estimatedActiveCurrentMa))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Wachstrom ist ungültig\"}");
    return;
  }
  if (server.hasArg("estimatedActiveSeconds") && !parseFloatArg("estimatedActiveSeconds", estimatedActiveSeconds))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Wachzeit ist ungültig\"}");
    return;
  }
  if (server.hasArg("estimatedSleepCurrentMa") && !parseFloatArg("estimatedSleepCurrentMa", estimatedSleepCurrentMa))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Deep-Sleep-Strom ist ungültig\"}");
    return;
  }

  if (mqttPort <= 0 || mqttPort > 65535)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"MQTT-Port ist ungültig\"}");
    return;
  }

  if (intervalSec < static_cast<long>(MIN_MEASUREMENT_INTERVAL_SEC) || intervalSec > static_cast<long>(MAX_MEASUREMENT_INTERVAL_SEC))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Messintervall ist ungültig\"}");
    return;
  }
  if (batteryCapacityMah < MIN_BATTERY_CAPACITY_MAH || batteryCapacityMah > MAX_BATTERY_CAPACITY_MAH)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Akkukapazität muss zwischen 50 und 10000 mAh liegen\"}");
    return;
  }
  if (batteryUsablePercent < MIN_BATTERY_USABLE_PERCENT || batteryUsablePercent > MAX_BATTERY_USABLE_PERCENT)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Nutzbare Akkukapazität muss zwischen 40 und 100 Prozent liegen\"}");
    return;
  }
  if (estimatedActiveCurrentMa < MIN_EST_ACTIVE_CURRENT_MA || estimatedActiveCurrentMa > MAX_EST_ACTIVE_CURRENT_MA)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Wachstrom muss zwischen 20 und 500 mA liegen\"}");
    return;
  }
  if (estimatedActiveSeconds < MIN_EST_ACTIVE_SECONDS || estimatedActiveSeconds > MAX_EST_ACTIVE_SECONDS)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Wachzeit muss zwischen 1 und 120 Sekunden liegen\"}");
    return;
  }
  if (estimatedSleepCurrentMa < MIN_EST_SLEEP_CURRENT_MA || estimatedSleepCurrentMa > MAX_EST_SLEEP_CURRENT_MA)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Deep-Sleep-Strom muss zwischen 0,01 und 20 mA liegen\"}");
    return;
  }

  if (mqttTopic.length() == 0)
    mqttTopic = defaultMqttTopic();
  if (mqttClient.length() == 0)
    mqttClient = hostName;
  if (mqttHost.length() > 128 || mqttUser.length() > 64 || mqttPassword.length() > 128)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"MQTT-Zugangsdaten sind zu lang\"}");
    return;
  }
  if (!mqttTopicIsValid(mqttTopic))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"MQTT-Topic darf keine Wildcards enthalten\"}");
    return;
  }
  if (!mqttClientIdIsValid(mqttClient))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Client-ID darf nur Buchstaben, Zahlen, Bindestrich und Unterstrich enthalten\"}");
    return;
  }

  preferences.putString("mqttHost", mqttHost);
  preferences.putUInt("mqttPort", static_cast<uint32_t>(mqttPort));
  preferences.putString("mqttUser", mqttUser);
  preferences.putString("mqttTopic", mqttTopic);
  preferences.putString("mqttClient", mqttClient);
  preferences.putBool("mqttRetain", mqttRetain);
  preferences.putBool("haDisc", haDiscovery);
  preferences.putULong("intervalSec", static_cast<uint32_t>(intervalSec));
  preferences.putFloat("batCapMah", batteryCapacityMah);
  preferences.putFloat("batUsePct", batteryUsablePercent);
  preferences.putFloat("actCurMa", estimatedActiveCurrentMa);
  preferences.putFloat("actSec", estimatedActiveSeconds);
  preferences.putFloat("slpCurMa", estimatedSleepCurrentMa);
  if (clearPassword)
  {
    preferences.remove("mqttPass");
  }
  else if (mqttPassword.length() > 0)
  {
    preferences.putString("mqttPass", mqttPassword);
  }

  sendJson(200, "{\"ok\":true,\"message\":\"Einstellungen gespeichert\"}");
}

void handleMqttTest()
{
  if (!requireAdminPassword())
    return;
  RuntimeSettings settings = loadRuntimeSettings();
  String message;
  if (!settingsReadyForLowPower(settings, message))
  {
    sendJson(400, "{\"ok\":false,\"message\":" + jsonString(message) + "}");
    return;
  }

  if (!ensureStationConnectedBlocking(WIFI_CONNECT_TIMEOUT_MS))
  {
    sendJson(504, "{\"ok\":false,\"message\":\"WLAN Verbindung fehlgeschlagen\"}");
    return;
  }

  updateSensor(true);
  updateBattery(true);
  bool ok = publishMeasurements(settings);
  if (!ok)
  {
    sendJson(502, "{\"ok\":false,\"message\":\"MQTT Test fehlgeschlagen\"}");
    return;
  }

  sendJson(200, "{\"ok\":true,\"message\":\"MQTT Test gesendet\"}");
}

void handlePowerStart()
{
  if (!requireAdminPassword())
    return;
  RuntimeSettings settings = loadRuntimeSettings();
  String message;
  if (!settingsReadyForLowPower(settings, message))
  {
    sendJson(400, "{\"ok\":false,\"message\":" + jsonString(message) + "}");
    return;
  }

  preferences.putBool("lowPower", true);
  lowPowerCycleScheduled = true;
  lowPowerCycleAt = millis() + 1500;
  sendJson(200, "{\"ok\":true,\"message\":\"Batterie-Betrieb startet\"}");
}

void handlePowerStop()
{
  if (!requireAdminPassword())
    return;
  preferences.putBool("lowPower", false);
  lowPowerCycleScheduled = false;
  measurementLedMode = false;
  sendJson(200, "{\"ok\":true,\"message\":\"Batterie-Betrieb deaktiviert\"}");
}

void handleBatteryCalibrate()
{
  if (!requireAdminPassword())
    return;
  if (!server.hasArg("actualVoltage"))
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Reale Akkuspannung fehlt\"}");
    return;
  }

  float actualVoltage = server.arg("actualVoltage").toFloat();
  if (actualVoltage < MIN_BATTERY_FULL_VOLTAGE || actualVoltage > MAX_BATTERY_FULL_VOLTAGE)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Voll geladener Akku muss zwischen 3,90 V und 4,35 V liegen\"}");
    return;
  }

  float calibrationSamples[MEASUREMENT_SAMPLE_COUNT];
  uint8_t calibrationCount = 0;
  for (uint8_t sample = 0; sample < MEASUREMENT_SAMPLE_COUNT; sample++)
  {
    float rawVoltage = NAN;
    if (readBatteryRawSample(rawVoltage))
      calibrationSamples[calibrationCount++] = rawVoltage;
    if (sample + 1 < MEASUREMENT_SAMPLE_COUNT)
      delay(MEASUREMENT_SAMPLE_GAP_MS);
  }
  if (calibrationCount > 0)
    applyBatteryRawVoltage(robustMean(calibrationSamples, calibrationCount));

  if (calibrationCount == 0 || isnan(batteryRawVoltage) || batteryRawVoltage <= 0.1f)
  {
    sendJson(500, "{\"ok\":false,\"message\":\"ADC-Messwert ist ungültig\"}");
    return;
  }

  float factor = actualVoltage / batteryRawVoltage;
  if (factor < MIN_BATTERY_CAL_FACTOR || factor > MAX_BATTERY_CAL_FACTOR)
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Kalibrierfaktor ausserhalb des erwarteten Bereichs\"}");
    return;
  }

  preferences.putFloat("batCal", factor);
  preferences.putFloat("batFullV", actualVoltage);
  batteryCalibrationFactor = factor;
  batteryFullVoltage = actualVoltage;
  applyBatteryRawVoltage(batteryRawVoltage);
  lastBatteryRead = millis();

  String json;
  json.reserve(220);
  json += "{";
  json += "\"ok\":true,";
  json += "\"message\":\"Akku kalibriert\",";
  json += "\"rawVoltage\":" + jsonNumber(batteryRawVoltage, 3) + ",";
  json += "\"voltage\":" + jsonNumber(batteryVoltage, 3) + ",";
  json += "\"calibrationFactor\":" + jsonNumber(batteryCalibrationFactor, 5) + ",";
  json += "\"fullVoltage\":" + jsonNumber(batteryFullVoltage, 3) + ",";
  json += "\"percent\":" + jsonNumber(batteryPercent, 1) + ",";
  json += "\"samples\":" + String(calibrationCount);
  json += "}";
  sendJson(200, json);
}

void handleBatteryCalibrationReset()
{
  if (!requireAdminPassword())
    return;
  preferences.remove("batCal");
  preferences.remove("batFullV");
  batteryCalibrationFactor = 1.0f;
  batteryFullVoltage = DEFAULT_BATTERY_FULL_VOLTAGE;
  updateBattery(true);
  sendJson(200, "{\"ok\":true,\"message\":\"Akku-Kalibrierung zurückgesetzt\"}");
}

void handleFactoryReset()
{
  if (!requireAdminPassword())
    return;
  if (!server.hasArg("confirm") || server.arg("confirm") != "RESET")
  {
    sendJson(400, "{\"ok\":false,\"message\":\"Bestaetigung fehlt\"}");
    return;
  }

  preferences.clear();
  preferences.putBool(FACTORY_SLEEP_SEEN_KEY, true);
  setupComplete = false;
  lowPowerCycleScheduled = false;
  sendJson(200, "{\"ok\":true,\"message\":\"Werkseinstellungen wiederhergestellt. Neustart läuft.\"}");
  delay(300);
  ESP.restart();
}

void handleFirmwareDone()
{
  if (!otaAuthorized)
  {
    sendJson(401, "{\"ok\":false,\"message\":\"Update-Passwort ist falsch\"}");
    return;
  }

  if (otaHasError || Update.hasError())
  {
    String message = otaMessage.length() > 0 ? otaMessage : updateErrorText();
    sendJson(500, "{\"ok\":false,\"message\":" + jsonString(message) + "}");
    return;
  }

  sendJson(200, "{\"ok\":true,\"message\":\"Update erfolgreich. Neustart läuft.\"}");
  otaShouldRestart = true;
}

void handleFirmwareUpload()
{
  markActivity();
  HTTPUpload &upload = server.upload();

  if (upload.status == UPLOAD_FILE_START)
  {
    otaAuthorized = adminPasswordMatches();
    otaHasError = false;
    otaShouldRestart = false;
    otaMessage = "";

    if (!otaAuthorized)
    {
      otaHasError = true;
      otaMessage = "Update-Passwort ist falsch";
      return;
    }

    debugLog("Firmware-Upload gestartet: " + upload.filename);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH))
    {
      otaHasError = true;
      otaMessage = updateErrorText();
      debugLog("OTA-Start fehlgeschlagen: " + otaMessage);
    }
    return;
  }

  if (!otaAuthorized || otaHasError)
    return;

  if (upload.status == UPLOAD_FILE_WRITE)
  {
    size_t written = Update.write(upload.buf, upload.currentSize);
    if (written != upload.currentSize)
    {
      otaHasError = true;
      otaMessage = updateErrorText();
      debugLog("OTA-Schreibvorgang fehlgeschlagen: " + otaMessage);
    }
    return;
  }

  if (upload.status == UPLOAD_FILE_END)
  {
    if (!Update.end(true))
    {
      otaHasError = true;
      otaMessage = updateErrorText();
      debugLog("OTA-Abschluss fehlgeschlagen: " + otaMessage);
    }
    else
    {
      debugLog("OTA-Update abgeschlossen: " + String(upload.totalSize) + " Bytes");
    }
    return;
  }

  if (upload.status == UPLOAD_FILE_ABORTED)
  {
    Update.abort();
    otaHasError = true;
    otaMessage = "Upload abgebrochen";
    debugLog("OTA-Update abgebrochen");
  }
}

void handleNotFound()
{
  String uri = server.uri();
  markActivity();

  if (server.method() == HTTP_OPTIONS)
  {
    server.sendHeader("Allow", "GET, POST, OPTIONS");
    server.send(204, "text/plain", "");
    return;
  }
  if (server.method() == HTTP_GET &&
      (uri == "/favicon.ico" || uri == "/robots.txt" || uri.startsWith("/apple-touch-icon")))
  {
    server.send(204, "text/plain", "");
    return;
  }
  if (server.method() == HTTP_GET && !uri.startsWith("/api/"))
  {
    redirectToPortal();
    return;
  }
  sendJson(404, "{\"ok\":false,\"message\":\"not found\"}");
}

void setupRoutes()
{
  server.on("/", HTTP_GET, handleRoot);
  server.on("/index.html", HTTP_GET, handleRoot);
  server.on("/generate_204", HTTP_GET, redirectToPortal);
  server.on("/hotspot-detect.html", HTTP_GET, handleRoot);
  server.on("/fwlink", HTTP_GET, redirectToPortal);
  server.on("/connecttest.txt", HTTP_GET, redirectToPortal);
  server.on("/api/auth/check", HTTP_POST, handleAuthCheck);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/debug/log", HTTP_GET, handleDebugLog);
  server.on("/api/debug/clear", HTTP_POST, handleDebugClear);
  server.on("/api/setup/status", HTTP_GET, handleSetupStatus);
  server.on("/api/setup/complete", HTTP_POST, handleSetupComplete);
  server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
  server.on("/api/wifi/connect", HTTP_POST, handleWifiConnect);
  server.on("/api/wifi/connect/status", HTTP_GET, handleWifiConnectionStatus);
  server.on("/api/wifi/forget", HTTP_POST, handleWifiForget);
  server.on("/api/settings", HTTP_GET, handleGetSettings);
  server.on("/api/settings", HTTP_POST, handleSaveSettings);
  server.on("/api/hardware", HTTP_GET, handleGetHardwareSettings);
  server.on("/api/hardware", HTTP_POST, handleSaveHardwareSettings);
  server.on("/api/i2c/scan", HTTP_POST, handleI2cScan);
  server.on("/api/hardware/led-test", HTTP_POST, handleStatusLedTest);
  server.on("/api/mqtt/test", HTTP_POST, handleMqttTest);
  server.on("/api/power/start", HTTP_POST, handlePowerStart);
  server.on("/api/power/stop", HTTP_POST, handlePowerStop);
  server.on("/api/battery/calibrate", HTTP_POST, handleBatteryCalibrate);
  server.on("/api/battery/calibration/reset", HTTP_POST, handleBatteryCalibrationReset);
  server.on("/api/factory-reset", HTTP_POST, handleFactoryReset);
  server.on("/api/firmware", HTTP_POST, handleFirmwareDone, handleFirmwareUpload);
  server.on(UriGlob("*"), HTTP_ANY, handleNotFound);
}

void setup()
{
  Serial.begin(115200);
  delay(300);
  wifiScanCache.reserve(4096);
  pinMode(STATUS_LED_PIN, OUTPUT);
  stopStatusLed();

  String suffix = chipSuffix();
  apSsid = "SHT45-" + suffix;
  hostName = "sht45-" + suffix;
  hostName.toLowerCase();

  analogReadResolution(12);
  analogSetPinAttenuation(VBATPIN, ADC_11db);

  preferences.begin("sht45wifi", false);
  if (shouldEnterFactorySleep())
    enterFactorySleep();

  beginI2cBus();

  loadHardwareSettings();
  loadDeviceIdentity(suffix);
  loadBatteryCalibration();
  savedSsid = preferenceString("ssid");
  savedPassword = preferenceString("password");
  apSsid = String(sensorType == "lm75" ? "LM75-" : "SHT45-") + suffix;

  sensorAvailable = probeSensor();
  sensorMessage = sensorAvailable ? "ok" : sensorModelName() + " bei " + sensorAddressHex() + " nicht gefunden";

  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER && preferences.getBool("lowPower", false))
  {
    if (performLowPowerCycle())
      return;
  }

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(false);
  applyWifiTxPower();

  IPAddress apIp(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(apIp, gateway, subnet);
  bool apStarted = WiFi.softAP(apSsid.c_str(), AP_PASSWORD, 1, 0, 4);
  if (!apStarted)
  {
    delay(150);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
    applyWifiTxPower();
    WiFi.softAPConfig(apIp, gateway, subnet);
    apStarted = WiFi.softAP(apSsid.c_str(), AP_PASSWORD, 1, 0, 4);
  }
  if (!apStarted)
    debugLog("Setup-WLAN konnte nicht gestartet werden");

  dnsServer.start(DNS_PORT, "*", apIp);
  setupRoutes();
  server.begin();
  markActivity();

  if (savedSsid.length() > 0)
  {
    connectStation();
  }

  updateSensor(true);
  updateBattery(true);

  debugLog(sensorModelName() + " Station ist bereit");
  debugLog("Setup-WLAN: " + apSsid);
  debugLog("Portal: http://" + WiFi.softAPIP().toString());
  debugLog("Lokale Adresse: http://" + mdnsHostName + ".local");
}

void loop()
{
  dnsServer.processNextRequest();
  server.handleClient();
  updateStatusLed();
  updateWifiCredentialTest();

  if (otaShouldRestart)
  {
    delay(800);
    ESP.restart();
  }

  if (stationConnectScheduled && static_cast<int32_t>(millis() - stationConnectAt) >= 0)
  {
    stationConnectScheduled = false;
    connectStation();
  }

  if (lowPowerCycleScheduled && millis() > lowPowerCycleAt)
  {
    performLowPowerCycle();
    lowPowerCycleScheduled = false;
  }

  updateSensor(false);
  updateBattery(false);
  updateMdns();
  updateIdleSleep();

  if (!wifiCredentialTestActive() && !stationConnectScheduled &&
      savedSsid.length() > 0 && WiFi.status() != WL_CONNECTED)
  {
    uint32_t now = millis();
    if (lastWifiAttempt == 0 || now - lastWifiAttempt > WIFI_RECONNECT_MS)
    {
      connectStation();
    }
  }
}
