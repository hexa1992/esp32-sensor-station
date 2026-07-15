import argparse
import json
import re
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from urllib.parse import urlparse


SOURCE = (Path(__file__).parent.parent / "src" / "web_page.h").read_text(encoding="utf-8")
PAGES = {
    match.group(1): match.group(3)
    for match in re.finditer(r'const char (\w+)\[\] PROGMEM = R"([A-Z]+)\((.*?)\)\2";', SOURCE, re.DOTALL)
}
scan_poll = 0
wifi_connect_poll = 0


def status_payload():
    return {
        "device": {
            "name": "SHT45 Teststation",
            "id": "AABBCCDDEEFF",
            "hostname": "sht45-test",
            "mdnsName": "sht45-test",
            "mdnsUrl": "http://sht45-test.local",
            "mdnsStarted": True,
            "setupComplete": True,
            "macAddress": "AA:BB:CC:DD:EE:FF",
            "chipModel": "ESP32-D0WDQ6",
            "cpuFreqMHz": 240,
            "heapSize": 327680,
            "freeHeap": 220000,
            "minFreeHeap": 205000,
            "flashChipSize": 4194304,
            "sketchSize": 1180000,
            "freeSketchSpace": 1966080,
            "otaSlotSize": 1966080,
            "otaHeadroom": 786080,
            "otaRunningSlot": "app0",
            "otaNextSlot": "app1",
            "version": "0.5.0",
            "build": "Preview",
            "uptimeSeconds": 123,
        },
        "sensor": {
            "ok": True,
            "message": "ok",
            "type": "sht45",
            "model": "SHT45",
            "address": 68,
            "addressHex": "0x44",
            "supportsHumidity": True,
            "temperatureC": 22.45,
            "temperatureF": 72.41,
            "humidity": 43.21,
            "dewPointC": 9.31,
        },
        "battery": {
            "voltage": 4.08,
            "rawVoltage": 4.12,
            "percent": 91.5,
            "state": "normal",
            "calibrationFactor": 0.99029,
            "fullVoltage": 4.18,
            "adcPin": 35,
        },
        "wifi": {
            "stationConnected": True,
            "stationStatus": "verbunden",
            "stationSsid": "Hausnetz",
            "stationIp": "192.168.2.127",
            "rssi": -48,
            "txPowerDbm": 13,
            "apSsid": "SHT45-DDEEFF",
            "apIp": "192.168.4.1",
            "apClients": 1,
        },
        "reliability": {
            "lastResult": "success",
            "lastError": "none",
            "successfulCycles": 41,
            "failedCycles": 1,
            "consecutiveFailures": 0,
            "wifiFailures": 1,
            "dnsFailures": 0,
            "brokerFailures": 0,
            "mqttFailures": 0,
            "pubackFailures": 0,
            "wakeBudgetFailures": 0,
            "lastAwakeMs": 2310,
            "wakeBudgetMs": 45000,
        },
        "configuration": {
            "schemaVersion": 1,
            "generation": 7,
            "activeSlot": "B",
        },
    }


class PreviewHandler(BaseHTTPRequestHandler):
    def send_payload(self, status, content_type, body):
        payload = body.encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)

    def send_json(self, status, body):
        self.send_payload(status, "application/json; charset=utf-8", json.dumps(body, ensure_ascii=False))

    def do_GET(self):
        global scan_poll, wifi_connect_poll
        path = urlparse(self.path).path
        if path == "/setup":
            self.send_payload(200, "text/html; charset=utf-8", PAGES["SETUP_HTML"])
        elif path == "/api/status":
            self.send_json(200, status_payload())
        elif path == "/api/setup/status":
            self.send_json(
                200,
                {
                    "complete": False,
                    "deviceName": "SHT45 Teststation",
                    "localName": "sht45-test",
                    "mdnsUrl": "http://sht45-test.local",
                    "apSsid": "SHT45-DDEEFF",
                    "apPassword": "sht45-setup",
                    "sensorType": "sht45",
                    "sensorAddressHex": "0x44",
                    "chipId": "AABBCCDDEEFF",
                },
            )
        elif path == "/api/wifi/scan":
            scan_poll += 1
            if scan_poll % 2:
                self.send_json(202, {"ok": True, "scanning": True, "networks": []})
            else:
                self.send_json(
                    200,
                    {
                        "ok": True,
                        "scanning": False,
                        "networks": [
                            {"ssid": "Hausnetz", "rssi": -42, "channel": 1, "secure": True},
                            {"ssid": "Werkstatt", "rssi": -67, "channel": 6, "secure": True},
                            {"ssid": "Gast", "rssi": -81, "channel": 11, "secure": False},
                        ],
                    },
                )
        elif path == "/api/wifi/connect/status":
            wifi_connect_poll += 1
            if wifi_connect_poll < 3:
                self.send_json(
                    200,
                    {
                        "ok": True,
                        "state": "connecting",
                        "testing": True,
                        "message": "WLAN-Verbindung wird geprüft",
                    },
                )
            else:
                self.send_json(
                    200,
                    {
                        "ok": True,
                        "state": "success",
                        "testing": False,
                        "message": "WLAN-Verbindung geprüft und gespeichert",
                        "setupComplete": True,
                        "mdnsUrl": "http://sht45-test.local",
                    },
                )
        elif path == "/api/settings":
            self.send_json(
                200,
                {
                    "mqtt": {
                        "host": "192.168.2.114",
                        "port": 1883,
                        "user": "",
                        "topic": "sht45/sht45-test",
                        "schemaVersion": 1,
                        "stateTopic": "sht45/sht45-test/state",
                        "metaTopic": "sht45/sht45-test/meta",
                        "clientId": "esp32ss-aabbccddeeff",
                        "integrationId": "esp32ss_aabbccddeeff",
                        "hardwareId": "esp32ss_aabbccddeeff",
                        "retain": False,
                        "haDiscovery": True,
                    },
                    "power": {
                        "intervalSec": 900,
                        "lowPowerEnabled": False,
                        "ready": True,
                        "readyMessage": "bereit",
                        "estimatedDays": 31.0,
                        "batteryCapacityMah": 500,
                        "batteryUsablePercent": 85,
                        "usableCapacityMah": 425,
                        "estimatedAverageCurrentMa": 0.57,
                        "estimatedActiveCurrentMa": 140,
                        "estimatedActiveSeconds": 2,
                        "estimatedSleepCurrentMa": 0.26,
                    },
                },
            )
        elif path == "/api/hardware":
            self.send_json(
                200,
                {
                    "sensorType": "sht45",
                    "sensorModel": "SHT45",
                    "sensorAddressHex": "0x44",
                    "sensorAvailable": True,
                    "wifiTxPower": 52,
                    "wifiTxPowerDbm": 13,
                    "idleSleepMinutes": 30,
                    "statusLedEnabled": True,
                    "statusLedDurationSeconds": 3,
                },
            )
        elif path == "/api/debug/log":
            self.send_payload(200, "text/plain; charset=utf-8", "[1.000 s] Vorschau gestartet\n")
        else:
            self.send_payload(200, "text/html; charset=utf-8", PAGES["INDEX_HTML"])

    def do_POST(self):
        global wifi_connect_poll
        path = urlparse(self.path).path
        if path in {"/api/wifi/connect", "/api/setup/complete"}:
            wifi_connect_poll = 0
            self.send_json(202, {"ok": True, "testing": True, "message": "WLAN-Verbindung wird geprüft"})
        elif path == "/api/auth/check":
            self.send_json(200, {"ok": True, "message": "Login erfolgreich"})
        else:
            self.send_json(200, {"ok": True, "message": "Vorschau erfolgreich"})

    def log_message(self, _format, *_args):
        return


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Lokale Vorschau der ESP32-Weboberfläche")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    HTTPServer((args.host, args.port), PreviewHandler).serve_forever()
