# Node-RED-Beispiel

Importiere `esp32-sensor-station-flow.json` über **Menü → Importieren → Zwischenablage/Datei**. Öffne anschließend den MQTT-Broker-Knoten und trage Host, Port sowie bei Bedarf Benutzername und Passwort ein.

Der mitgelieferte Topic-Filter `sensor-station/+/state` passt für Neuinstallationen. Bei einem aktualisierten Gerät mit eigener Topic-Basis muss er entsprechend geändert werden, beispielsweise auf `sht45/wohnzimmer/state`.

Der Flow akzeptiert ausschließlich `schema_version = 1`, prüft `sensor_ok` und legt eine kompakte systemneutrale Ansicht unter `msg.measurement` ab. Die vollständige Original-Payload bleibt unter `msg.payload` erhalten.
