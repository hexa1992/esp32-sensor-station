import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
MAIN = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")
WEB = (ROOT / "src" / "web_page.h").read_text(encoding="utf-8")
VERSION = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
VERSION_HEADER = (ROOT / "src" / "version.h").read_text(encoding="utf-8")
errors = []


def require(condition, message):
    if not condition:
        errors.append(message)


# Home Assistant discovery contract.
discovery_pattern = re.compile(
    r'publishDiscoverySensor\(client,\s*settings,\s*"([^"]+)",\s*"[^"]+",\s*"([^"]*)",'
    r'\s*"([^"]*)",\s*"([^"]*)",\s*"{{ value_json\.([^ }]+) }}"',
    re.MULTILINE,
)
discoveries = {
    object_id: {
        "device_class": device_class,
        "state_class": state_class,
        "unit": unit,
        "value": value,
    }
    for object_id, device_class, state_class, unit, value in discovery_pattern.findall(MAIN)
}
expected_discoveries = {
    "temperature": ("temperature", "°C", "temperature_c"),
    "humidity": ("humidity", "%", "humidity_percent"),
    "dew_point": ("temperature", "°C", "dew_point_c"),
    "battery_percent": ("battery", "%", "battery_percent"),
    "battery_voltage": ("voltage", "V", "battery_voltage"),
    "rssi": ("signal_strength", "dBm", "rssi"),
    "awake_time": ("duration", "s", "awake_seconds"),
}
for object_id, (device_class, unit, value) in expected_discoveries.items():
    require(object_id in discoveries, f"Discovery fehlt: {object_id}")
    if object_id in discoveries:
        discovery = discoveries[object_id]
        require(discovery["device_class"] == device_class, f"Falsche device_class bei {object_id}")
        require(discovery["unit"] == unit, f"Falsche Einheit bei {object_id}: {discovery['unit']!r}")
        require(discovery["value"] == value, f"Falsches value_template bei {object_id}")
        require(f'"\\"{value}\\":" + ' in MAIN, f"State-Payload enthält {value} nicht")

require('"\\\\u00b0C"' not in MAIN, "Temperatur-Einheit ist doppelt escaped")
require('"°C"' in MAIN, "Echte UTF-8-Temperatur-Einheit fehlt")

# Public release metadata.
require(re.fullmatch(r"\d+\.\d+\.\d+", VERSION) is not None, "VERSION nutzt kein SemVer")
require(f'#define FIRMWARE_VERSION "{VERSION}"' in VERSION_HEADER, "VERSION und src/version.h unterscheiden sich")
require("FIRMWARE_VERSION" in MAIN, "Firmware-Version wird im Code nicht verwendet")
require("sw_version" in MAIN, "Home Assistant Discovery enthält keine Firmware-Version")
require("firmware_version" in MAIN, "MQTT-State enthält keine Firmware-Version")
require('id="firmwareVersion"' in WEB and 'id="infoVersion"' in WEB, "Weboberfläche zeigt die Firmware-Version nicht an")
for path in (
    "CHANGELOG.md",
    "hardware/enclosure/README.md",
    "hardware/enclosure/fusion/.gitkeep",
    "hardware/enclosure/step/.gitkeep",
    "hardware/enclosure/stl/.gitkeep",
    "hardware/enclosure/3mf/.gitkeep",
    "hardware/enclosure/images/.gitkeep",
):
    require((ROOT / path).exists(), f"Release-/Hardware-Datei fehlt: {path}")

# NVS keys are limited to 15 characters by ESP-IDF.
preference_keys = set(
    re.findall(
        r'preferences\.(?:getString|getUInt|getInt|getBool|getULong|getFloat|putString|putUInt|'
        r'putInt|putBool|putULong|putFloat|remove|isKey)\("([^"]+)"',
        MAIN,
    )
)
for key in sorted(preference_keys):
    require(len(key) <= 15, f"NVS-Schlüssel ist länger als 15 Zeichen: {key}")

# Battery lookup table must stay ordered and monotonic.
battery_points = [
    (float(voltage), float(percent))
    for voltage, percent in re.findall(r"\{(\d+\.\d+)f,\s*(\d+\.\d+)f\}", MAIN)
][:8]
require(len(battery_points) == 8, "Akku-Kennlinie konnte nicht vollständig gelesen werden")
for previous, current in zip(battery_points, battery_points[1:]):
    require(current[0] > previous[0], "Akku-Spannungspunkte sind nicht streng aufsteigend")
    require(current[1] > previous[1], "Akku-Prozentpunkte sind nicht streng aufsteigend")

# Web pages: unique IDs and all $("id") references must resolve.
html_blocks = [
    match.group(2)
    for match in re.finditer(r'R"([A-Z]+)\((.*?)\)\1";', WEB, re.DOTALL)
]
require(len(html_blocks) == 2, "Dashboard und Setup-Seite wurden nicht beide gefunden")
for page_number, html in enumerate(html_blocks, start=1):
    ids = re.findall(r'\sid="([^"]+)"', html)
    duplicate_ids = sorted({item for item in ids if ids.count(item) > 1})
    require(not duplicate_ids, f"Seite {page_number} hat doppelte IDs: {duplicate_ids}")
    references = set(re.findall(r'\$\("([^"]+)"\)', html))
    missing = sorted(references - set(ids))
    require(not missing, f"Seite {page_number} referenziert fehlende IDs: {missing}")

# Route and blocking-operation regression checks.
routes = re.findall(r'server\.on\("([^"]+)",\s*(HTTP_[A-Z]+)', MAIN)
require(len(routes) == len(set(routes)), "Doppelte HTTP-Route mit gleicher Methode gefunden")
require("WiFi.scanNetworks(false" not in MAIN, "Blockierender WLAN-Scan ist wieder aktiv")
require("int16_t result = WiFi.scanNetworks(" in MAIN, "Asynchroner WLAN-Scan fehlt")
require("enum class WifiScanState" in MAIN, "Eigener WLAN-Scan-Zustandsautomat fehlt")
require("WifiScanState::FastRunning" in MAIN, "Schneller WLAN-Scan fehlt")
require("WifiScanState::DeepRunning" in MAIN, "Gründlicher WLAN-Scan fehlt")
require("WIFI_SCAN_REFRESH_GUARD_MS" in MAIN, "Schutz gegen parallele Scan-Neustarts fehlt")
require("WIFI_SCAN_RADIO_RECOVERY_MS" in MAIN, "Funk-Erholung nach fehlgeschlagener Anmeldung fehlt")
require('debugLog("WLAN-Suche Durchlauf 1/2 ohne Treffer")' in MAIN, "Automatischer gründlicher Retry fehlt")
require('debugLog("WLAN-Suche wird nach Fehler automatisch wiederholt")' in MAIN, "Automatischer Scan-Retry fehlt")
require("wifiRadioRecoveryNeeded = true;" in MAIN, "Fehlgeschlagene WLAN-Anmeldung markiert keine Funk-Erholung")
require("Wire.setTimeOut(" in MAIN, "I2C-Timeout fehlt")
require("pinMode(I2C_SDA_PIN, INPUT_PULLUP);" in MAIN, "Interner SDA-Pull-up fehlt")
require("pinMode(I2C_SCL_PIN, INPUT_PULLUP);" in MAIN, "Interner SCL-Pull-up fehlt")
require("Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_CLOCK_HZ);" in MAIN, "I2C wird nicht mit den Feather-Pins gestartet")
require("Wire.setClock(I2C_CLOCK_HZ);" in MAIN, "I2C-Takt wird nicht explizit gesetzt")
require("void recoverI2cBus(bool logMessage = true)" in MAIN, "I2C-Bus-Recovery fehlt")
require("bool i2cBusLooksStuck()" in MAIN, "I2C-Recovery unterscheidet keinen fehlenden Sensor von festhängendem Bus")
require('server.on("/api/i2c/scan", HTTP_POST, handleI2cScan);' in MAIN, "I2C-Scanner-Route fehlt")
require('"\\"devices\\":["' in MAIN, "I2C-Scanner liefert keine Adressliste")
require('"i2cScanBtn"' in WEB and "scanI2cBus" in WEB, "I2C-Scanner fehlt in der Weboberfläche")
require('server.on("/api/auth/check", HTTP_POST, handleAuthCheck);' in MAIN, "Login-Prüfroute fehlt")
require('server.on(UriGlob("*"), HTTP_ANY, handleNotFound);' in MAIN, "Catch-all-Route fehlt")

# Factory shipping mode: a blank device should sleep once after flashing.
require('FACTORY_SLEEP_SEEN_KEY = "factorySeen"' in MAIN, "Factory-Mode-Marker fehlt")
require("bool shouldEnterFactorySleep()" in MAIN, "Factory-Mode-Erkennung fehlt")
require("void enterFactorySleep()" in MAIN, "Factory-Mode-Schlaf fehlt")
require("esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);" in MAIN, "Factory-Mode hat keinen endlosen Deep-Sleep")
setup_start = MAIN.find("void setup()\n{")
setup_end = MAIN.find("\n}\n\nvoid loop", setup_start)
setup_body = MAIN[setup_start:setup_end] if setup_start >= 0 and setup_end > setup_start else ""
require(
    setup_body.find('preferences.begin("sht45wifi", false);') <
    setup_body.find("shouldEnterFactorySleep()") <
    setup_body.find("beginI2cBus();") <
    setup_body.find("WiFi.persistent(false);"),
    "Factory-Mode greift nicht vor I2C und WLAN",
)
factory_reset_start = MAIN.find("void handleFactoryReset()")
factory_reset_end = MAIN.find("\n}\n\nvoid handleFirmwareDone", factory_reset_start)
factory_reset_body = MAIN[factory_reset_start:factory_reset_end] if factory_reset_start >= 0 else ""
require(
    "preferences.clear();" in factory_reset_body
    and "preferences.putBool(FACTORY_SLEEP_SEEN_KEY, true);" in factory_reset_body,
    "Werkseinstellungen würden wieder in den Auslieferungsmodus fallen",
)

# Averaged wake-up measurement contract.
sample_count_match = re.search(r"MEASUREMENT_SAMPLE_COUNT\s*=\s*(\d+)", MAIN)
require(sample_count_match is not None, "Anzahl der Mehrfachmessungen fehlt")
if sample_count_match:
    sample_count = int(sample_count_match.group(1))
    require(sample_count >= 5 and sample_count % 2 == 1, "Mehrfachmessung benötigt mindestens fünf ungerade Samples")
require("float robustMean(" in MAIN, "Robuste Mittelwertbildung fehlt")
require("collectAveragedMeasurements();" in MAIN, "Messzyklus verwendet keine Mehrfachmessung")
require("collectAveragedRssi();" in MAIN, "WLAN-Signal wird im Messzyklus nicht gemittelt")
require('"measurement_samples\\":" + String(averagedSensorSamples)' in MAIN, "Sensor-Samplezahl fehlt im MQTT-State")
require('"battery_samples\\":" + String(averagedBatterySamples)' in MAIN, "Akku-Samplezahl fehlt im MQTT-State")
require('"battery_raw_voltage\\":" + jsonNumber(batteryRawVoltage, 3)' in MAIN, "Rohe Akkuspannung fehlt im MQTT-State")
require("awake_seconds" in MAIN and "publishMeasurements(settings, cycleStartedAt)" in MAIN, "Echte Wachzeit wird nicht im Messzyklus veröffentlicht")
require("float calibrationSamples[MEASUREMENT_SAMPLE_COUNT]" in MAIN, "Akku-Kalibrierung verwendet keine Messreihe")

# Runtime estimate calibration must be persisted and editable.
require("DEFAULT_BATTERY_USABLE_PERCENT = 85.0f" in MAIN, "Standardreserve für nutzbare Akkukapazität fehlt")
require("DEFAULT_EST_ACTIVE_SECONDS = 2.0f" in MAIN, "Standard-Wachzeit passt nicht zur schnellen Messung")
for key in ("batCapMah", "batUsePct", "actCurMa", "actSec", "slpCurMa"):
    require(key in preference_keys, f"Laufzeitwert wird nicht dauerhaft gespeichert: {key}")
require("estimateBatteryDays(const RuntimeSettings &settings)" in MAIN, "Laufzeitschätzung nutzt nicht die gespeicherten Einstellungen")
require("batteryUsablePercent" in MAIN and "usableCapacityMah" in MAIN, "API liefert die Akkureserve nicht aus")
for element_id in (
    "batteryCapacityMah",
    "batteryUsablePercent",
    "estimatedActiveCurrentMa",
    "estimatedActiveSeconds",
    "estimatedSleepCurrentMa",
    "averageCurrentLabel",
):
    require(f'id="{element_id}"' in WEB, f"Laufzeitfeld fehlt in der Oberfläche: {element_id}")
require("usableCapacityMah()" in WEB and "averageCurrentForInterval" in WEB, "Weboberfläche berechnet die neue Laufzeitvorschau nicht")

cycle_match = re.search(r"bool performLowPowerCycle\(\)\s*\{(.*?)\n\}", MAIN, re.DOTALL)
require(cycle_match is not None, "Messzyklus konnte nicht geprüft werden")
if cycle_match:
    cycle = cycle_match.group(1)
    require(
        cycle.find("WiFi.mode(WIFI_OFF)") < cycle.find("collectAveragedMeasurements()") < cycle.find("connectStationForLowPower("),
        "Mehrfachmessung muss bei ausgeschaltetem WLAN vor dem Verbindungsaufbau erfolgen",
    )

# Representative robust-mean simulation: the highest and lowest values are discarded.
def robust_mean(values):
    ordered = sorted(values)
    usable = ordered[1:-1] if len(ordered) >= 5 else ordered
    return sum(usable) / len(usable)


simulated_voltage = robust_mean([4.181, 4.179, 4.180, 4.260, 4.178, 4.182, 4.120])
require(abs(simulated_voltage - 4.18) < 0.002, "Robuste Mittelwert-Simulation ist instabil")

# The short ID must use the individual final MAC bytes, not the shared vendor bytes.
for shift in ("mac >> 24", "mac >> 32", "mac >> 40"):
    require(shift in MAIN, f"Geräte-ID verwendet {shift} nicht")

# First-run setup must remain usable while AP and station share one radio.
setup_grace_match = re.search(r"SETUP_CONNECT_GRACE_MS\s*=\s*(\d+)", MAIN)
require(setup_grace_match is not None, "Schonfrist vor dem WLAN-Kanalwechsel fehlt")
if setup_grace_match:
    require(int(setup_grace_match.group(1)) >= 5000, "Schonfrist nach dem Setup ist zu kurz")
require("void cancelWifiScan()" in MAIN, "Abbruch einer laufenden WLAN-Suche fehlt")
setup_handler_start = MAIN.find("void handleSetupComplete()\n{")
setup_handler_end = MAIN.find("\n}\n\nvoid handleGetSettings", setup_handler_start)
setup_handler = MAIN[setup_handler_start:setup_handler_end]
require(
    'preferences.putString("ssid"' not in setup_handler,
    "Setup speichert WLAN weiterhin vor einem erfolgreichen Verbindungstest",
)
require("enum class WifiCredentialTestState" in MAIN, "Zustandsautomat für WLAN-Zugangsdaten fehlt")
require("WIFI_CREDENTIAL_TEST_TIMEOUT_MS" in MAIN, "Timeout für WLAN-Verbindungstest fehlt")
require("WIFI_CREDENTIAL_DISCONNECT_MS" in MAIN, "Trennphase vor dem WLAN-Test fehlt")
require("void updateWifiCredentialTest()" in MAIN, "WLAN-Verbindungstest wird nicht ausgewertet")
require("void commitWifiCredentialTest()" in MAIN, "Erfolgsroutine für geprüfte WLAN-Daten fehlt")
commit_start = MAIN.find("void commitWifiCredentialTest()")
commit_end = MAIN.find("\n}\n\nvoid beginWifiCredentialTest", commit_start)
commit_handler = MAIN[commit_start:commit_end]
require(
    'preferences.putString("ssid", pendingWifiSsid)' in commit_handler,
    "Geprüfte WLAN-Daten werden in der Erfolgsroutine nicht gespeichert",
)
require(
    MAIN.find("commitWifiCredentialTest();", MAIN.find("void updateWifiCredentialTest()"))
    > MAIN.find("status == WL_CONNECTED", MAIN.find("void updateWifiCredentialTest()")),
    "WLAN-Daten werden nicht erst nach WL_CONNECTED übernommen",
)
require(
    "wifiCredentialDisconnectIssued" in MAIN
    and MAIN.find("WiFi.disconnect(false, false);", MAIN.find("void updateWifiCredentialTest()"))
    < MAIN.find("WiFi.begin(pendingWifiSsid.c_str()", MAIN.find("void updateWifiCredentialTest()")),
    "Neue Zugangsdaten werden ohne vorherige Trennphase getestet",
)
require(
    'server.on("/api/wifi/connect/status", HTTP_GET, handleWifiConnectionStatus);' in MAIN,
    "Statusroute für den asynchronen WLAN-Test fehlt",
)
setup_page = html_blocks[1] if len(html_blocks) > 1 else ""
dashboard_page = html_blocks[0] if html_blocks else ""
require("let setupSubmitting = false;" in setup_page, "Schutz gegen doppelte Setup-Anfragen fehlt")
require("adminPassword: admin" in setup_page, "Wiederholte Setup-Anfrage ist nicht authentifizierbar")
require("if (window.PointerEvent)" in setup_page, "Touch-Fallback für iPadOS fehlt")
require("cancelSetupScanPolling();" in setup_page, "Browserseitiger Scan-Abbruch fehlt")
require("waitForSetupWifiTest(admin)" in setup_page, "Setup wartet nicht auf den WLAN-Verbindungstest")
require("waitForWifiConnection(admin)" in dashboard_page, "WLAN-Seite wartet nicht auf den Verbindungstest")
require("let refresh = true;" in setup_page, "Setup-Scan startet nach einem Fehler nicht neu")
require("let refresh = true;" in dashboard_page, "Dashboard-Scan startet nach einem Fehler nicht neu")
require(
    "loadSetupStatus();\n    scanNetworks();" not in setup_page,
    "WLAN-Suche startet weiterhin unnötig beim Laden des Assistenten",
)

require(
    "function normalizeLocalName(value, trimEdges = true)" in setup_page
    and 'normalizeLocalName($("localName").value, false)' in setup_page
    and 'addEventListener("blur", commitLocalNameInput)' in setup_page,
    "Lokaler Netzwerkname entfernt Bindestriche weiterhin schon beim Tippen",
)
require(
    "Loginpasswort" in setup_page and "Gerätepasswort" not in setup_page,
    "Einrichtungssetup verwendet nicht konsequent Loginpasswort",
)
require(
    "let lowPowerStartInProgress = false;" in dashboard_page
    and "fetchJsonWithTimeout" in dashboard_page
    and 'window.addEventListener("pageshow"' in dashboard_page
    and 'button.textContent = "Betrieb starten";' in dashboard_page,
    "Start-Button kann nach einem Startversuch weiterhin blockiert bleiben",
)
require(
    '"factoryResetConfirm"' in dashboard_page
    and "updateFactoryResetControls" in dashboard_page
    and "window.prompt" not in dashboard_page,
    "Werkseinstellungen verwenden weiterhin einen mobilen Browser-Prompt",
)
require(
    'class="login-screen"' in dashboard_page
    and "loginWithPassword" in dashboard_page
    and "restoreLogin();" in dashboard_page
    and "logoutBtn" in dashboard_page,
    "Dashboard hat keinen zentralen Login",
)
require(
    "storeAdminPassword" not in dashboard_page,
    "Alte Passwortfeld-Speicherlogik ist weiterhin aktiv",
)
require("cursor: wait;" not in WEB, "Deaktivierte Buttons zeigen weiterhin einen Ladecursor")

if errors:
    print("VALIDATION FAILED")
    for error in errors:
        print(f"- {error}")
    sys.exit(1)

print(
    "VALIDATION OK: "
    f"{len(discoveries)} Discovery-Sensoren, "
    f"{len(preference_keys)} NVS-Schlüssel, "
    f"{len(routes)} HTTP-Routen, "
    f"{len(html_blocks)} Webseiten"
)
