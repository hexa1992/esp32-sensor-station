# Zuverlässigkeit und Hardware-in-the-Loop-Tests

Firmware 0.4.0 begrenzt einen autonomen Messzyklus auf 45 Sekunden. WLAN, DNS, TCP/MQTT, CONNACK und jedes PUBACK teilen sich dieses globale Budget. Nur eindeutig vorübergehende MQTT-Fehler werden einmal nach 400 ms erneut versucht. Dauerhafte Fehler wie falsche Zugangsdaten oder eine Ablehnung durch den Broker werden nicht wiederholt.

## Diagnose

Die Status-API `/api/status` enthält den Block `reliability`. Der MQTT-State enthält dieselben Zähler in `snake_case`. Die Werte beschreiben abgeschlossene autonome Messzyklen und bleiben über Deep Sleep erhalten. Zusätzlich schreibt die Firmware einen CRC32-geschützten, verschleißarm aktualisierten Diagnose-Checkpoint in den Flash. Der erste Fehler, ein geänderter Fehlertyp, die Erholung nach einer Fehlerfolge sowie regelmäßige Zwischenstände werden gespeichert. Dadurch bleiben die für die Fehlersuche wichtigen Werte auch nach Reset oder Stromausfall verfügbar, ohne bei jedem erfolgreichen Messzyklus in den Flash zu schreiben.

`last_cycle_error` kann unter anderem folgende Werte liefern:

- `wifi_ssid_not_found`, `wifi_auth_failed`, `wifi_timeout`
- `dns_failed`, `broker_connect_failed`
- `mqtt_connack_timeout`, `mqtt_auth_failed`, `mqtt_rejected`
- `mqtt_protocol_error`, `mqtt_write_failed`, `mqtt_puback_timeout`
- `wake_budget_exhausted`
- Sensor- und Akkufehler aus dem Messpfad

Der aktuelle Sensorstatus bleibt getrennt in `sensor_ok` und `error_code`. `last_cycle_error` bezieht sich auf den vorherigen vollständig abgeschlossenen Batteriezyklus.

## Sicherer Konfigurationsspeicher

Benutzereinstellungen werden als versionierter Datensatz mit CRC32 in zwei NVS-Slots gespeichert. Beim Speichern schreibt die Firmware zunächst den inaktiven Slot, liest ihn zurück, prüft Größe, Version, Generation und CRC und markiert ihn erst danach als aktiv. Beim Boot wird der neueste gültige Slot gewählt. Ein Stromverlust während des Schreibens lässt dadurch den letzten gültigen Datensatz unangetastet.

Bestehende Installationen mit den bisherigen einzelnen NVS-Schlüsseln werden beim ersten Start automatisch migriert. WLAN-, MQTT-, Sensor-, Akku- und Betriebseinstellungen bleiben dabei erhalten.

## Testmatrix auf echter Hardware

Vor jedem Ausfalltest die aktuelle MQTT-Konfiguration notieren. Nach einem Test den ESP32 per Reset in den Wartungsmodus bringen, `/api/status` beziehungsweise die Geräteinformationen prüfen und die ursprüngliche Konfiguration wiederherstellen. Der letzte relevante Diagnose-Checkpoint muss dabei erhalten bleiben.

| Test | Vorbereitung | Erwarteter Befund |
|---|---|---|
| Normalbetrieb | Regulären Broker verwenden und Batterie-Betrieb starten | `successfulCycles` steigt, `consecutiveFailures` wird 0 |
| WLAN nicht erreichbar | Test-WLAN kurz abschalten, einen Zyklus abwarten | `wifi_timeout` oder `wifi_ssid_not_found`; Schlaf spätestens nach dem Budget |
| DNS-Fehler | Brokerhost vorübergehend auf einen garantiert unbekannten Namen setzen | `dns_failed`, keine unbeschränkte Wiederholung |
| Broker nicht erreichbar | Freie lokale IP oder geschlossenen Port verwenden | `broker_connect_failed` |
| CONNACK fehlt | Fehlerserver im Modus `no-connack` verwenden | `mqtt_connack_timeout` |
| Anmeldung abgelehnt | Fehlerserver im Modus `auth-reject` verwenden | `mqtt_auth_failed`, keine Wiederholung |
| PUBACK fehlt | Fehlerserver im Modus `no-puback` verwenden | `mqtt_puback_timeout`, höchstens eine Wiederholung |
| Wiederanlauf | Danach wieder den regulären Broker eintragen | Nächster Zyklus erfolgreich; `consecutiveFailures` wird 0 |

## MQTT-Fehlerserver

Der mitgelieferte Testserver benötigt nur Python und lauscht standardmäßig auf TCP-Port 1884:

```powershell
python tools\mqtt_fault_server.py --mode no-puback
```

Als Broker wird am ESP32 die LAN-IP des Rechners und Port `1884` eingetragen. Windows Firewall muss eingehende Verbindungen für diesen Test zulassen. Weitere Modi sind `normal`, `no-connack` und `auth-reject`. Der Server ist ausschließlich ein lokales Testwerkzeug und kein produktiver MQTT-Broker.

## Abnahmekriterien

- Kein autonomer Fehlerpfad hält den ESP32 unbegrenzt wach.
- Ein dauerhafter Fehler erzeugt pro Messintervall genau einen fehlgeschlagenen Zyklus.
- Nach Wiederherstellung von WLAN und Broker sendet das Gerät ohne Werkseinstellungen oder Neueinrichtung weiter.
- Home-Assistant-IDs, Entity-Namen und Topic-Basis bleiben durch alle Tests unverändert.
- Ein unterbrochener Speichervorgang kann höchstens die gerade angeforderte Änderung verwerfen, nicht die vorherige gültige Konfiguration zerstören.

## Abgenommener Web-Installer-Test

Am 18. Juli 2026 wurde der öffentliche Web-Installer für Version 0.5.0 mit einem Adafruit ESP32 Feather HUZZAH32 und angeschlossenem SHT45 Ende-zu-Ende getestet. Dabei wurde die Option **Gerät löschen** bewusst aktiviert.

Erfolgreich geprüft wurden:

- Download und vollständige USB-Installation der öffentlich bereitgestellten Firmware
- Löschen der bisherigen WLAN-, MQTT- und Geräteeinstellungen
- Auslieferungsmodus, Reset und automatisches Öffnen des Einrichtungsassistenten über das Setup-WLAN
- Einrichtung im 2,4-GHz-Heimnetz und anschließende Erreichbarkeit über die lokale Geräteadresse
- erfolgreicher MQTT-Verbindungstest
- automatische Home-Assistant-Discovery mit Firmwareversion 0.5.0, Hardware- und Seriennummerninformationen, Messwerten für Temperatur, Luftfeuchte, Taupunkt und Akku sowie den vorgesehenen Diagnoseentitäten

Damit ist der Veröffentlichungsweg vom GitHub-Release über GitHub Pages bis zur frischen Inbetriebnahme und Home-Assistant-Integration auf echter Referenzhardware für Version 0.5.0 bestätigt.
