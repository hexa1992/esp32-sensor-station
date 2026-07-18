import gzip
import io
import json
import math
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
MAIN = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")
WEB = (ROOT / "src" / "web_page.h").read_text(encoding="utf-8")
ASSET_PATH = ROOT / "src" / "web_assets_gzip.h"
ASSETS = ASSET_PATH.read_text(encoding="utf-8") if ASSET_PATH.exists() else ""
PLATFORMIO = (ROOT / "platformio.ini").read_text(encoding="utf-8")
PARTITIONS = (ROOT / "partitions_ota.csv").read_text(encoding="utf-8") if (ROOT / "partitions_ota.csv").exists() else ""
VERSION = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
VERSION_HEADER = (ROOT / "src" / "version.h").read_text(encoding="utf-8")
CI_WORKFLOW = (ROOT / ".github" / "workflows" / "firmware-ci.yml").read_text(encoding="utf-8") if (ROOT / ".github" / "workflows" / "firmware-ci.yml").exists() else ""
RELEASE_WORKFLOW = (ROOT / ".github" / "workflows" / "release.yml").read_text(encoding="utf-8") if (ROOT / ".github" / "workflows" / "release.yml").exists() else ""
PAGES_WORKFLOW = (ROOT / ".github" / "workflows" / "pages.yml").read_text(encoding="utf-8") if (ROOT / ".github" / "workflows" / "pages.yml").exists() else ""
INSTALLER = (ROOT / "web-installer" / "index.html").read_text(encoding="utf-8") if (ROOT / "web-installer" / "index.html").exists() else ""
RELEASE_PACKAGER = (ROOT / "tools" / "package_release.py").read_text(encoding="utf-8") if (ROOT / "tools" / "package_release.py").exists() else ""
REPRODUCIBLE_BUILD = (ROOT / "tools" / "configure_reproducible_build.py").read_text(encoding="utf-8") if (ROOT / "tools" / "configure_reproducible_build.py").exists() else ""
LICENSING = (ROOT / "LICENSING.md").read_text(encoding="utf-8") if (ROOT / "LICENSING.md").exists() else ""
THIRD_PARTY_NOTICES = (ROOT / "THIRD_PARTY_NOTICES.md").read_text(encoding="utf-8") if (ROOT / "THIRD_PARTY_NOTICES.md").exists() else ""
errors = []


def require(condition, message):
    if not condition:
        errors.append(message)


def gzip_asset(payload):
    buffer = io.BytesIO()
    with gzip.GzipFile(filename="", mode="wb", fileobj=buffer, compresslevel=9, mtime=0) as archive:
        archive.write(payload)
    return buffer.getvalue()


def load_strict_json(path):
    try:
        return json.loads(
            path.read_text(encoding="utf-8"),
            parse_constant=lambda value: (_ for _ in ()).throw(ValueError(value)),
        )
    except (OSError, ValueError, json.JSONDecodeError) as error:
        errors.append(f"Ungültiges JSON in {path.relative_to(ROOT)}: {error}")
        return None


def json_type_matches(value, expected):
    if expected == "null":
        return value is None
    if expected == "boolean":
        return isinstance(value, bool)
    if expected == "integer":
        return isinstance(value, int) and not isinstance(value, bool)
    if expected == "number":
        return isinstance(value, (int, float)) and not isinstance(value, bool) and math.isfinite(value)
    if expected == "string":
        return isinstance(value, str)
    if expected == "array":
        return isinstance(value, list)
    if expected == "object":
        return isinstance(value, dict)
    return True


def validate_json_value(value, schema, path="$"):
    issues = []
    expected_types = schema.get("type")
    if isinstance(expected_types, str):
        expected_types = [expected_types]
    if expected_types and not any(json_type_matches(value, item) for item in expected_types):
        return [f"{path}: Typ {expected_types} erwartet"]

    if "const" in schema and value != schema["const"]:
        issues.append(f"{path}: Wert muss {schema['const']!r} sein")
    if "enum" in schema and value not in schema["enum"]:
        issues.append(f"{path}: Wert {value!r} ist nicht erlaubt")
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        if "minimum" in schema and value < schema["minimum"]:
            issues.append(f"{path}: Wert liegt unter dem Minimum")
        if "maximum" in schema and value > schema["maximum"]:
            issues.append(f"{path}: Wert liegt über dem Maximum")
    if isinstance(value, str):
        if "minLength" in schema and len(value) < schema["minLength"]:
            issues.append(f"{path}: String ist zu kurz")
        if "pattern" in schema and re.fullmatch(schema["pattern"], value) is None:
            issues.append(f"{path}: String entspricht nicht dem Muster")
    if isinstance(value, list):
        if "minItems" in schema and len(value) < schema["minItems"]:
            issues.append(f"{path}: Array ist zu kurz")
        if schema.get("uniqueItems") and len({json.dumps(item, sort_keys=True) for item in value}) != len(value):
            issues.append(f"{path}: Array enthält doppelte Werte")
        if "items" in schema:
            for index, item in enumerate(value):
                issues.extend(validate_json_value(item, schema["items"], f"{path}[{index}]"))
    if isinstance(value, dict):
        for key in schema.get("required", []):
            if key not in value:
                issues.append(f"{path}: Pflichtfeld {key} fehlt")
        for key, property_schema in schema.get("properties", {}).items():
            if key in value:
                issues.extend(validate_json_value(value[key], property_schema, f"{path}.{key}"))
    for conditional in schema.get("allOf", []):
        condition_matches = not validate_json_value(value, conditional.get("if", {}), path)
        selected = conditional.get("then" if condition_matches else "else")
        if selected:
            issues.extend(validate_json_value(value, selected, path))
    return issues


# Home Assistant discovery contract.
discovery_pattern = re.compile(
    r'publishDiscoverySensor\(client,\s*(?:context,\s*)?settings,\s*"([^"]+)",\s*"[^"]+",\s*"([^"]*)",'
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

# Stable Home Assistant identity and discovery lifecycle.
require("String buildDeviceHardwareId()" in MAIN, "Hardwarebasierte Geräte-ID fehlt")
require("String buildMqttBrokerClientId()" in MAIN, "Hardwarebasierte MQTT-Client-ID fehlt")
require("void loadStableIntegrationIdentity(const String &legacyClientId)" in MAIN, "Integrations-ID-Migration fehlt")
require(
    'String legacyMqttClientId = preferenceString("mqttClient");' in MAIN
    and "setupComplete && mqttClientIdIsValid(migrationCandidate)" in MAIN,
    "Bestehende MQTT-Client-ID wird nicht migrationssicher übernommen",
)
require(
    "settings.mqttClientId = mqttBrokerClientId.length() > 0 ? mqttBrokerClientId : buildMqttBrokerClientId();" in MAIN,
    "MQTT-Verbindung verwendet keine hardwarebasierte Client-ID",
)
require('server.hasArg("mqttClient")' not in MAIN, "MQTT-Client-ID ist serverseitig weiterhin änderbar")
require('preferences.putString("mqttClient"' not in MAIN, "Veränderliche MQTT-Client-ID wird weiterhin gespeichert")
require(
    'String uniqueId = homeAssistantIntegrationId + "_" + objectId;' in MAIN
    and '"\\"name\\":" + jsonString(deviceDisplayName)' in MAIN,
    "Sichtbarer Gerätename und stabile Home-Assistant-ID sind nicht getrennt",
)
require('"\\"expire_after\\":" + String(homeAssistantExpireAfter(settings))' in MAIN, "Discovery hat kein expire_after")
require('"\\"entity_category\\":\\"diagnostic\\"' in MAIN, "Diagnoseentitäten sind nicht klassifiziert")
require('"\\"enabled_by_default\\":false' in MAIN, "Diagnoseentitäten sind standardmäßig nicht deaktiviert")
require('"\\"origin\\":{"' in MAIN and "support_url" in MAIN, "Discovery-Origin fehlt")
require("bool removeHomeAssistantDiscovery(WiFiClient &client, MqttOperationContext &context)" in MAIN, "Discovery-Cleanup fehlt")
require("HA_DISCOVERY_CLEANUP_KEY" in MAIN, "Persistenter Discovery-Cleanup-Marker fehlt")
require("bool shouldPublishHomeAssistantDiscovery(bool forceDiscovery)" in MAIN, "Discovery-Zeitplan fehlt")
require("haDiscoveryElapsedSeconds >= HA_DISCOVERY_REFRESH_SECONDS" in MAIN, "Tägliche Discovery-Aktualisierung fehlt")
require(
    'preferences.getString(HA_DISCOVERY_FIRMWARE_KEY, "") != FIRMWARE_VERSION' in MAIN,
    "Firmwarewechsel erzwingt keine Discovery-Aktualisierung",
)
require("publishMeasurements(settings, 0, true," in MAIN, "Manueller MQTT-Test erzwingt Discovery nicht")
require(
    "void enterLowPowerStartupSleep()" in MAIN
    and "esp_sleep_enable_timer_wakeup(LOW_POWER_STARTUP_SLEEP_US);" in MAIN,
    "Sauberer Neustart vor dem ersten Batterie-Messzyklus fehlt",
)
require(
    "lowPowerCycleScheduled = false;\n    enterLowPowerStartupSleep();" in MAIN,
    "Batteriebetrieb startet weiterhin im noch stoppenden WLAN-Zustand",
)
startup_sleep_body = MAIN.split("void enterLowPowerStartupSleep()", 1)[1].split("void enterDeepSleep", 1)[0]
require(
    startup_sleep_body.count("WiFi.mode(WIFI_OFF);") == 1
    and "WiFi.softAPdisconnect" not in startup_sleep_body
    and "WiFi.disconnect" not in startup_sleep_body,
    "Der Übergangs-Deep-Sleep schaltet den WLAN-Treiber nicht atomar ab",
)

# Open MQTT/JSON contract version 1.
contract_paths = {
    "state_schema": ROOT / "docs" / "mqtt" / "state-v1.schema.json",
    "meta_schema": ROOT / "docs" / "mqtt" / "meta-v1.schema.json",
    "state_fixture": ROOT / "tests" / "fixtures" / "mqtt-state-v1.json",
    "meta_fixture": ROOT / "tests" / "fixtures" / "mqtt-meta-v1.json",
    "node_red_flow": ROOT / "examples" / "node-red" / "esp32-sensor-station-flow.json",
}
for name, path in contract_paths.items():
    require(path.exists(), f"MQTT-Vertragsdatei fehlt: {name}")

state_schema = load_strict_json(contract_paths["state_schema"]) if contract_paths["state_schema"].exists() else None
meta_schema = load_strict_json(contract_paths["meta_schema"]) if contract_paths["meta_schema"].exists() else None
state_fixture = load_strict_json(contract_paths["state_fixture"]) if contract_paths["state_fixture"].exists() else None
meta_fixture = load_strict_json(contract_paths["meta_fixture"]) if contract_paths["meta_fixture"].exists() else None
node_red_flow = load_strict_json(contract_paths["node_red_flow"]) if contract_paths["node_red_flow"].exists() else None

if state_schema and state_fixture:
    state_issues = validate_json_value(state_fixture, state_schema)
    require(not state_issues, "MQTT-State-Beispiel verletzt das Schema: " + "; ".join(state_issues))
    invalid_state = dict(state_fixture)
    invalid_state["sensor_ok"] = False
    invalid_state["error_code"] = None
    require(
        bool(validate_json_value(invalid_state, state_schema)),
        "MQTT-State-Schema akzeptiert sensor_ok=false ohne Fehlercode",
    )
if meta_schema and meta_fixture:
    meta_issues = validate_json_value(meta_fixture, meta_schema)
    require(not meta_issues, "MQTT-Meta-Beispiel verletzt das Schema: " + "; ".join(meta_issues))

state_builder = MAIN.split("String measurementPayload(const RuntimeSettings &settings, uint32_t awakeMs)", 1)
state_builder = state_builder[1].split("bool publishMeasurements", 1)[0] if len(state_builder) == 2 else ""
meta_builder = MAIN.split("String mqttMetaPayload(const RuntimeSettings &settings)", 1)
meta_builder = meta_builder[1].split("bool shouldPublishMqttMeta", 1)[0] if len(meta_builder) == 2 else ""
state_cpp_fields = set(re.findall(r'payload \+= "\\"([a-z0-9_]+)\\":', state_builder))
meta_cpp_fields = set(re.findall(r'payload \+= "\\"([a-z0-9_]+)\\":', meta_builder))
if state_schema:
    require(
        set(state_schema.get("required", [])) <= state_cpp_fields,
        "Firmware-State enthält nicht alle Pflichtfelder des MQTT-Schemas",
    )
if meta_schema:
    require(
        set(meta_schema.get("required", [])) <= meta_cpp_fields,
        "Firmware-Metadaten enthalten nicht alle Pflichtfelder des MQTT-Schemas",
    )

require("constexpr uint8_t MQTT_SCHEMA_VERSION = 1;" in MAIN, "MQTT-Schemaversion 1 fehlt")
require('RTC_DATA_ATTR uint32_t measurementSequence = 0;' in MAIN, "Messsequenz überlebt Deep Sleep nicht")
require(MAIN.count("advanceMeasurementSequence();") == 2, "Messsequenz wird nicht genau einmal je Messpfad erhöht")
require('"\\"sensor_ok\\":" + jsonBool(readingOk)' in MAIN, "MQTT-State enthält keinen Sensorstatus")
require('"\\"error_code\\":" + (errorCode.length()' in MAIN, "MQTT-State enthält keinen Fehlercode")
require('mqttPublish(client, context, mqttMetaTopic(settings), mqttMetaPayload(settings), true)' in MAIN, "MQTT-Meta ist nicht retained")
require('mqttPublish(client, context, mqttStateTopic(settings), payload, settings.mqttRetain)' in MAIN, "MQTT-State ignoriert die Retain-Einstellung")
require('preferences.getBool("mqttRetain", false)' in MAIN, "Retain ist bei Neuinstallationen nicht standardmäßig aus")
require('DEFAULT_MQTT_TOPIC_ROOT = "sensor-station"' in MAIN, "Neue MQTT-Topic-Basis ist nicht hardwarezentriert")
require("markMqttMetaDirty();" in MAIN and "confirmMqttMetaPublished();" in MAIN, "MQTT-Meta-Lebenszyklus fehlt")
require(
    'id="mqttStateTopic"' in WEB and 'id="mqttMetaTopic"' in WEB and "Retained Messwerte" in WEB,
    "MQTT-Vertrag oder Retain-Risiko wird in der Oberfläche nicht erklärt",
)
if isinstance(node_red_flow, list):
    node_types = {node.get("type") for node in node_red_flow if isinstance(node, dict)}
    topics = {node.get("topic") for node in node_red_flow if isinstance(node, dict) and node.get("type") == "mqtt in"}
    require({"mqtt in", "json", "function", "debug", "mqtt-broker"} <= node_types, "Node-RED-Flow ist unvollständig")
    require("sensor-station/+/state" in topics and "sensor-station/+/meta" in topics, "Node-RED-Flow hört nicht auf State und Meta")
else:
    require(False, "Node-RED-Flow ist kein JSON-Array")

# Reliability block: bounded wake time, classified failures and Deep-Sleep counters.
wake_budget_match = re.search(r"LOW_POWER_WAKE_BUDGET_MS\s*=\s*(\d+)", MAIN)
require(wake_budget_match is not None, "Globales Wachzeitbudget fehlt")
if wake_budget_match:
    wake_budget_ms = int(wake_budget_match.group(1))
    require(15000 <= wake_budget_ms <= 60000, "Wachzeitbudget liegt außerhalb des sicheren Bereichs")
require("uint32_t cycleDeadlineMs = cycleStartedAt + LOW_POWER_WAKE_BUDGET_MS;" in MAIN, "Messzyklus setzt keine globale Deadline")
require("remainingUntil(context.deadlineMs)" in MAIN, "MQTT berücksichtigt die globale Deadline nicht")
require("MQTT_RETRY_BACKOFF_MS" in MAIN and "attempt < 2" in MAIN, "MQTT-Wiederholung ist nicht hart begrenzt")
require("mqttErrorIsRetryable(communicationError)" in MAIN, "Dauerhafte MQTT-Fehler werden unnötig wiederholt")
require("WiFi.hostByName(settings.mqttHost.c_str(), brokerAddress)" in MAIN, "DNS wird nicht getrennt geprüft")
for error_code in (
    "wifi_ssid_not_found",
    "wifi_auth_failed",
    "wifi_timeout",
    "dns_failed",
    "broker_connect_failed",
    "mqtt_connack_timeout",
    "mqtt_auth_failed",
    "mqtt_rejected",
    "mqtt_protocol_error",
    "mqtt_write_failed",
    "mqtt_puback_timeout",
    "wake_budget_exhausted",
):
    require(f'return "{error_code}";' in MAIN, f"Zuverlässigkeits-Fehlercode fehlt: {error_code}")
require("RTC_DATA_ATTR ReliabilityCounters reliabilityCounters" in MAIN, "Diagnosezähler überleben Deep Sleep nicht")
require("recordLowPowerCycleResult(cycleOk, cycleError, awakeMs);" in MAIN, "Messzyklus schreibt keine Diagnosezähler")
require("RELIABILITY_CHECKPOINT_KEY" in MAIN, "Persistenter Diagnose-Checkpoint fehlt")
require("reliabilityCheckpointCrc32" in MAIN, "CRC32-Schutz des Diagnose-Checkpoints fehlt")
require("writeReliabilityCheckpoint()" in MAIN, "Diagnose-Checkpoint wird nicht geschrieben")
for field in (
    "successful_cycles",
    "failed_cycles",
    "consecutive_failures",
    "wifi_failures",
    "dns_failures",
    "broker_failures",
    "mqtt_failures",
    "puback_failures",
    "wake_budget_failures",
    "last_cycle_awake_ms",
    "wake_budget_ms",
):
    require(field in state_cpp_fields, f"MQTT-Diagnosefeld fehlt: {field}")

# Versioned and power-loss-safe configuration storage.
require("struct ConfigRecordV1" in MAIN, "Versionierter Konfigurationsdatensatz fehlt")
require("CONFIG_SCHEMA_VERSION = 1" in MAIN, "Konfigurations-Schemaversion fehlt")
require("uint32_t configurationCrc32(const ConfigRecordV1 &record)" in MAIN, "CRC-Prüfung der Konfiguration fehlt")
require("CONFIG_SLOT_A_KEY" in MAIN and "CONFIG_SLOT_B_KEY" in MAIN, "Zwei Konfigurationsspeicherplätze fehlen")
commit_config = MAIN.split("bool commitConfiguration(const ConfigRecordV1 &candidate)", 1)
commit_config = commit_config[1].split("void initializeConfigurationStore()", 1)[0] if len(commit_config) == 2 else ""
require("preferences.putBytes(targetKey" in commit_config, "Konfiguration wird nicht als atomarer Datensatz geschrieben")
require("readConfigurationSlot(targetKey, verified)" in commit_config, "Neu geschriebene Konfiguration wird nicht verifiziert")
require(
    commit_config.find("readConfigurationSlot(targetKey, verified)") < commit_config.find("preferences.putUChar(CONFIG_ACTIVE_KEY"),
    "Konfigurationsslot wird vor seiner Prüfung aktiviert",
)
require("loadLegacyConfiguration(migrated);" in MAIN, "Migration bestehender Einzeleinstellungen fehlt")
require(
    MAIN.find("initializeConfigurationStore();") < MAIN.find("if (shouldEnterFactorySleep())"),
    "Konfiguration wird zu spät im Bootablauf geprüft",
)
for path in (ROOT / "docs" / "reliability" / "README.md", ROOT / "tools" / "mqtt_fault_server.py"):
    require(path.exists(), f"Zuverlässigkeits-Testdatei fehlt: {path.relative_to(ROOT)}")
fault_server_path = ROOT / "tools" / "mqtt_fault_server.py"
if fault_server_path.exists():
    try:
        compile(fault_server_path.read_text(encoding="utf-8"), str(fault_server_path), "exec")
    except SyntaxError as error:
        require(False, f"MQTT-Fehlerserver enthält einen Syntaxfehler: {error}")
require(
    all(f'id="{element_id}"' in WEB for element_id in ("infoLastCycle", "infoCycleTotals", "infoCycleError", "infoConfigStore")),
    "Zuverlässigkeitsdiagnose fehlt in der Geräteoberfläche",
)
require("data.error_code" in WEB, "Der manuelle MQTT-Test zeigt den klassifizierten Fehlercode nicht an")
require(
    'jsonString("MQTT Test fehlgeschlagen (" + mqttErrorCode + ")")' in MAIN,
    "Die MQTT-API liefert den Fehlercode nicht abwärtskompatibel im Meldungstext",
)

# Public release metadata.
require(re.fullmatch(r"\d+\.\d+\.\d+", VERSION) is not None, "VERSION nutzt kein SemVer")
require(f'#define FIRMWARE_VERSION "{VERSION}"' in VERSION_HEADER, "VERSION und src/version.h unterscheiden sich")
require("FIRMWARE_VERSION" in MAIN, "Firmware-Version wird im Code nicht verwendet")
require("sw_version" in MAIN, "Home Assistant Discovery enthält keine Firmware-Version")
require("firmware_version" in MAIN, "MQTT-State enthält keine Firmware-Version")
require('id="firmwareVersion"' in WEB and 'id="infoVersion"' in WEB, "Weboberfläche zeigt die Firmware-Version nicht an")

# Compressed web delivery, OTA partition headroom and update hardening.
require('#include "web_assets_gzip.h"' in MAIN and '#include "web_page.h"' not in MAIN, "Firmware nutzt nicht die komprimierten Webressourcen")
require('server.sendHeader("Content-Encoding", "gzip")' in MAIN, "Gzip-Kennzeichnung der Webseiten fehlt")
require('server.sendHeader("Vary", "Accept-Encoding")' in MAIN, "HTTP-Vary-Header für Gzip fehlt")
require("pre:tools/generate_web_assets.py" in PLATFORMIO, "Webressourcen werden vor dem Build nicht erzeugt")
require("board_build.partitions = partitions_ota.csv" in PLATFORMIO, "OTA-Partitionslayout ist nicht aktiviert")
require("post:tools/check_firmware_size.py" in PLATFORMIO, "OTA-Kompatibilitätsprüfung fehlt im Build")
require(PARTITIONS.count("0x1E0000") == 2, "OTA-Layout besitzt nicht zwei 1.875-MiB-Slots")
require("0x9000,  0x5000" in PARTITIONS and "0xe000,  0x2000" in PARTITIONS, "NVS- oder OTA-Metadatenadresse wurde verschoben")
require("LEGACY_OTA_SLOT_SIZE = 0x140000" in (ROOT / "tools" / "check_firmware_size.py").read_text(encoding="utf-8"), "Legacy-OTA-Größenlimit fehlt")
require("OTA_PASSWORD" not in MAIN and "sht45-update" not in MAIN, "Universelles OTA-Passwort ist weiterhin aktiv")
require('authorization.startsWith("Bearer ")' in MAIN, "Authorization-Header wird nicht ausgewertet")
require("?token=" not in WEB and 'xhr.setRequestHeader("Authorization"' in WEB, "Passwort wird weiterhin in einer URL übertragen")
require('xhr.setRequestHeader("X-Firmware-Size"' in WEB and "server.collectHeaders(collectedHeaders, 1);" in MAIN, "OTA-Dateigröße wird nicht sicher übertragen")
require("Update.begin(otaExpectedSize, U_FLASH)" in MAIN and "Update.end(false)" in MAIN, "OTA nutzt keine exakte Größenprüfung")
require("upload.buf[0] != 0xE9" in MAIN, "ESP32-Imagekopf wird vor dem OTA-Schreiben nicht geprüft")
require('\\"otaHeadroom\\":' in MAIN and "device.otaHeadroom" in WEB, "Tatsächliche OTA-Reserve wird nicht angezeigt")
require("esp_ota_get_running_partition()" in MAIN and 'id="otaActiveSlot"' in WEB, "Aktiver OTA-Slot wird nicht diagnostiziert")

# Reproducible releases and beginner installation.
require(
    "platform = platformio/espressif32@6.13.0" in PLATFORMIO,
    "ESP32-Buildplattform ist nicht exakt versionsfixiert",
)
require(
    "pre:tools/configure_reproducible_build.py" in PLATFORMIO
    and 'env["ENV"]["SOURCE_DATE_EPOCH"]' in REPRODUCIBLE_BUILD,
    "Reproduzierbarer Quellzeitstempel fehlt im Build",
)
source_date_epoch = (ROOT / "SOURCE_DATE_EPOCH").read_text(encoding="ascii").strip() if (ROOT / "SOURCE_DATE_EPOCH").exists() else ""
require(
    source_date_epoch.isdigit() and int(source_date_epoch or "0") > 0,
    "SOURCE_DATE_EPOCH fehlt oder ist kein positiver Unix-Zeitstempel",
)
require(
    "post:tools/package_release.py" in PLATFORMIO
    and "SHA256SUMS.txt" in RELEASE_PACKAGER
    and "manifest.json" in RELEASE_PACKAGER
    and "factory.bin" in RELEASE_PACKAGER,
    "Automatische Release-Paketierung ist unvollständig",
)
require(
    'PLATFORMIO_CORE_VERSION: "6.1.19"' in CI_WORKFLOW
    and "python tools/validate_firmware.py" in CI_WORKFLOW
    and "python tools/validate_release.py" in CI_WORKFLOW
    and "actions/cache@v6" in CI_WORKFLOW
    and "actions/upload-artifact@v7" in CI_WORKFLOW,
    "Firmware-CI validiert oder veröffentlicht Build-Artefakte nicht vollständig",
)
require(
    'tags:\n      - "v*"' in RELEASE_WORKFLOW
    and '"v${version}"' in RELEASE_WORKFLOW
    and "gh release create" in RELEASE_WORKFLOW
    and "actions/cache@v6" in RELEASE_WORKFLOW
    and "--draft" in RELEASE_WORKFLOW,
    "Release-Workflow prüft Versionstags oder erzeugt keinen kontrollierten Entwurf",
)
require(
    "types:\n      - published" in PAGES_WORKFLOW
    and "actions/cache@v6" in PAGES_WORKFLOW
    and "actions/configure-pages@v6" in PAGES_WORKFLOW
    and "actions/upload-pages-artifact@v5" in PAGES_WORKFLOW
    and "actions/deploy-pages@v5" in PAGES_WORKFLOW
    and "cp dist/* _site/" in PAGES_WORKFLOW,
    "Web-Installer wird nicht aus einem veröffentlichten Release erzeugt",
)
require(
    "esp-web-tools@10.2.1" in INSTALLER
    and '<esp-web-install-button manifest="manifest.json">' in INSTALLER
    and "Firmware installieren" in INSTALLER,
    "Web-Installer fehlt oder verwendet keine festgelegte ESP-Web-Tools-Version",
)
require(
    (ROOT / "docs" / "installation" / "README.md").exists()
    and (ROOT / "docs" / "releasing" / "README.md").exists(),
    "Installations- oder Release-Anleitung fehlt",
)
require(
    (ROOT / "tools" / "preview_installer.py").exists(),
    "Lokale Web-Installer-Vorschau fehlt",
)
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
for constant_name, key in re.findall(r'constexpr const char \*(\w+_KEY) = "([^"]+)"', MAIN):
    require(len(key) <= 15, f"NVS-Schlüssel {constant_name} ist länger als 15 Zeichen: {key}")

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
require(ASSET_PATH.exists(), "Generierter Gzip-Webheader fehlt")
named_html_blocks = {
    match.group(1): match.group(3)
    for match in re.finditer(r'const char (\w+)\[\] PROGMEM = R"([A-Z]+)\((.*?)\)\2";', WEB, re.DOTALL)
}
for page_name in ("INDEX_HTML", "SETUP_HTML"):
    html = named_html_blocks.get(page_name)
    array_match = re.search(rf"const uint8_t {page_name}_GZ\[\] PROGMEM = \{{(.*?)\}};", ASSETS, re.DOTALL)
    require(html is not None, f"Webquelle fehlt: {page_name}")
    require(array_match is not None, f"Komprimierte Webressource fehlt: {page_name}")
    if html is not None and array_match is not None:
        actual = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})", array_match.group(1)))
        expected = gzip_asset(html.encode("utf-8"))
        require(actual == expected, f"Komprimierte Webressource ist veraltet: {page_name}")
        try:
            require(gzip.decompress(actual).decode("utf-8") == html, f"Gzip-Rückprüfung fehlgeschlagen: {page_name}")
        except (OSError, UnicodeDecodeError):
            require(False, f"Ungültige Gzip-Webressource: {page_name}")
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
require(
    "preservedIntegrationId" in factory_reset_body
    and "preferences.putString(INTEGRATION_ID_KEY, preservedIntegrationId);" in factory_reset_body,
    "Werkseinstellungen erhalten die stabile Home-Assistant-ID nicht",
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
require(
    "awake_seconds" in MAIN and "publishMeasurements(settings, cycleStartedAt, false, cycleDeadlineMs" in MAIN,
    "Echte Wachzeit wird nicht im Messzyklus veröffentlicht",
)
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
    "copyConfigurationString(updated.ssid, pendingWifiSsid);" in commit_handler
    and "commitConfiguration(updated)" in commit_handler,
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
required_license_files = {
    "LICENSE": "MIT License",
    "LICENSES/MIT.txt": "MIT License",
    "LICENSES/CERN-OHL-P-2.0.txt": "CERN Open Hardware Licence Version 2 - Permissive",
    "LICENSES/CC-BY-4.0.txt": "Creative Commons Attribution 4.0 International",
    "LICENSES/LGPL-2.1-or-later.txt": "GNU LESSER GENERAL PUBLIC LICENSE",
    "LICENSES/Apache-2.0.txt": "Apache License",
}
for relative_path, expected_heading in required_license_files.items():
    license_path = ROOT / relative_path
    require(license_path.is_file(), f"Lizenztext fehlt: {relative_path}")
    if license_path.is_file():
        require(
            expected_heading in license_path.read_text(encoding="utf-8"),
            f"Lizenztext ist unerwartet: {relative_path}",
        )
require(
    all(identifier in LICENSING for identifier in ("MIT", "CERN-OHL-P-2.0", "CC BY 4.0")),
    "Projektlizenzierung beschreibt nicht alle drei Geltungsbereiche",
)
require(
    "Arduino core for the ESP32 2.0.17" in THIRD_PARTY_NOTICES
    and "ESP-IDF 4.4.7" in THIRD_PARTY_NOTICES
    and "PlatformIO Espressif 32 platform 6.13.0" in THIRD_PARTY_NOTICES,
    "Fremdlizenzhinweise passen nicht zu den festgelegten Build-Abhängigkeiten",
)
require(
    "LICENSE-MIT.txt" in RELEASE_PACKAGER
    and "LICENSE-LGPL-2.1-or-later.txt" in RELEASE_PACKAGER
    and "THIRD_PARTY_NOTICES.md" in RELEASE_PACKAGER,
    "Release-Paket enthält nicht alle Lizenz- und Hinweisdateien",
)
require(
    "env.Depends(release_target" in RELEASE_PACKAGER
    and "RELEASE_INPUT_FILES" in RELEASE_PACKAGER,
    "Release-Paket wird bei reinen Lizenzänderungen nicht neu erzeugt",
)
require(
    "LICENSING.md" in INSTALLER,
    "Web-Installer verlinkt die Projektlizenzierung nicht",
)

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
