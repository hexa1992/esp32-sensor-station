# MQTT-Vertrag Version 1

Die ESP32 Sensor Station veröffentlicht einen Home-Assistant-neutralen JSON-State. Home Assistant, Node-RED, openHAB, ioBroker, Domoticz und eigene Anwendungen können dadurch dieselben Daten ohne gerätespezifischen Sonderpfad verwenden.

## Topic-Basis

Neue Installationen verwenden automatisch:

```text
sensor-station/<hardware_id>
```

Beispiel:

```text
sensor-station/esp32ss_a1b2c3d4e5f6
```

Aktualisierte Geräte behalten ihre bisher konfigurierte Topic-Basis. Die Geräteoberfläche zeigt das daraus abgeleitete State- und Meta-Topic schreibgeschützt an.

## Kanonische Topics

| Relatives Topic | QoS | Retain | Zweck |
|---|---:|---:|---|
| `state` | 1 | standardmäßig nein | Vollständiger Messzustand |
| `meta` | 1 | ja | Geräte-, Schema- und Fähigkeitsinformationen |
| `temperature` | 1 | Benutzereinstellung | Kompatibilitätstopic |
| `humidity` | 1 | Benutzereinstellung | Kompatibilitätstopic, nur SHT45 |
| `battery_percent` | 1 | Benutzereinstellung | Kompatibilitätstopic |
| `battery_voltage` | 1 | Benutzereinstellung | Kompatibilitätstopic |

Neue Integrationen sollten `state` und optional `meta` verwenden. Die Einzeltopics bleiben für bestehende Anwendungen erhalten.

Die Option „Messwerte im Broker behalten“ steuert `state` und die vier Einzeltopics gemeinsam. Sie ist bei neuen Installationen ausgeschaltet. Beim Update bleibt eine bereits gespeicherte Einstellung unverändert. Das `meta`-Topic und Home-Assistant-Discovery sind unabhängig davon immer retained.

## State-Payload

Ein gültiges SHT45-Beispiel liegt unter [mqtt-state-v1.json](../../tests/fixtures/mqtt-state-v1.json), das maschinenlesbare Schema unter [state-v1.schema.json](state-v1.schema.json).

Wichtige Regeln:

- `schema_version` ist für diesen Vertrag `1`.
- `sequence` steigt mit jeder abgeschlossenen Messung und bleibt über Deep Sleep erhalten. Nach einem normalen Neustart oder Stromverlust beginnt sie erneut bei `1`.
- `hardware_id` identifiziert die physische ESP32-Hardware dauerhaft.
- Ungültige oder nicht unterstützte Messgrößen sind JSON `null`, niemals `nan`, `inf`, leere Strings oder erfundene Ersatzwerte.
- `sensor_ok=false` bedeutet, dass die Sensormessung ungültig ist. `error_code` enthält dann einen stabilen maschinenlesbaren Code.
- `last_cycle_result`, `last_cycle_error` und die Ausfallzähler beschreiben den vorherigen vollständig abgeschlossenen autonomen Messzyklus.
- Die Diagnosezähler bleiben über Deep Sleep erhalten. Nach einem Kaltstart können sie wieder bei null beginnen.
- `wake_budget_ms` nennt die maximale geplante Wachzeit eines autonomen Zyklus; aktuell sind es 45000 ms.
- Dezimalzahlen verwenden unabhängig von der Browsersprache immer einen Punkt.
- Zusätzliche optionale Felder dürfen innerhalb von Version 1 ergänzt werden. Verbraucher sollen unbekannte Felder ignorieren.

### Fehlercodes

| `error_code` | Bedeutung |
|---|---|
| `null` | Sensormessung gültig |
| `sensor_not_found` | Konfigurierter Sensor antwortet nicht auf der I²C-Adresse |
| `sensor_no_valid_samples` | Eine vollständige Messreihe lieferte keinen gültigen Sensorwert |
| `sensor_read_failed` | Sensor vorhanden, Messung jedoch fehlgeschlagen |

`battery_state` verwendet die festen Werte `unknown`, `critical`, `low`, `good` und `full`.

### Verbindungs- und Zyklusfehler

`last_cycle_error` ist vom aktuellen Sensorfeld `error_code` getrennt. Es unterscheidet WLAN (`wifi_ssid_not_found`, `wifi_auth_failed`, `wifi_timeout`), DNS (`dns_failed`), TCP/Broker (`broker_connect_failed`), MQTT-Verbindungs- und Anmeldefehler, Schreib- und Protokollfehler, fehlende PUBACKs sowie `wake_budget_exhausted`. Die vollständige Liste steht im JSON-Schema.

Die kumulierten Felder `successful_cycles`, `failed_cycles`, `consecutive_failures`, `wifi_failures`, `dns_failures`, `broker_failures`, `mqtt_failures`, `puback_failures` und `wake_budget_failures` erleichtern eine systemneutrale Zustandsüberwachung.

## Meta-Payload

Das retained Meta-Topic wird nach Power-On, Firmware-, MQTT- oder Sensorkonfigurationsänderungen und bei einem manuellen MQTT-Test aktualisiert. Es enthält keine Kennwörter oder WLAN-Zugangsdaten.

Ein Beispiel liegt unter [mqtt-meta-v1.json](../../tests/fixtures/mqtt-meta-v1.json), das Schema unter [meta-v1.schema.json](meta-v1.schema.json).

`capabilities` zeigt, welche Messgrößen der konfigurierte Sensor unterstützt. Ein LM75 meldet beispielsweise nur `temperature` und `battery`; ein SHT45 zusätzlich `humidity` und `dew_point`.

`configuration_schema_version` beschreibt die interne, atomar gespeicherte Konfigurationsstruktur. Es handelt sich nicht um eine neue MQTT-Vertragsversion.

## Test mit Mosquitto

Für die Standard-Topic-Basis:

```powershell
mosquitto_sub -h homeassistant.local -t "sensor-station/+/state" -q 1 -v
mosquitto_sub -h homeassistant.local -t "sensor-station/+/meta" -q 1 -v
```

Bei einer bestehenden eigenen Topic-Basis wird das Filtertopic entsprechend angepasst.

## Node-RED

Der Flow [esp32-sensor-station-flow.json](../../examples/node-red/esp32-sensor-station-flow.json) kann direkt in Node-RED importiert werden. Danach werden Broker und Topic-Filter an die eigene Installation angepasst. Der Flow prüft `schema_version`, verwirft unbekannte Vertragsversionen und gibt den neutralen State strukturiert im Debug-Fenster aus.

## Home Assistant

Home Assistant liest dieselbe `state`-Payload über MQTT Discovery. Die stabilen Entity-IDs und sichtbaren Gerätenamen aus Firmware 0.2 bleiben unverändert; für den offenen Vertrag wird kein zweiter Datenpfad erzeugt.
