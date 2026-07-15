import argparse
import socket
import time


def receive_exact(connection, length):
    data = bytearray()
    while len(data) < length:
        chunk = connection.recv(length - len(data))
        if not chunk:
            raise ConnectionError("Verbindung wurde geschlossen")
        data.extend(chunk)
    return bytes(data)


def receive_packet(connection):
    first = receive_exact(connection, 1)[0]
    multiplier = 1
    remaining = 0
    for _ in range(4):
        encoded = receive_exact(connection, 1)[0]
        remaining += (encoded & 0x7F) * multiplier
        if encoded & 0x80 == 0:
            return first, receive_exact(connection, remaining)
        multiplier *= 128
    raise ValueError("Ungültige MQTT Remaining Length")


def publish_packet_id(header, body):
    qos = (header >> 1) & 0x03
    if qos == 0 or len(body) < 4:
        return None
    topic_length = (body[0] << 8) | body[1]
    position = 2 + topic_length
    if position + 2 > len(body):
        raise ValueError("Ungültiges MQTT PUBLISH-Paket")
    return (body[position] << 8) | body[position + 1]


def serve_connection(connection, address, mode):
    connection.settimeout(70)
    header, _ = receive_packet(connection)
    if header >> 4 != 1:
        raise ValueError("Erstes Paket ist kein MQTT CONNECT")
    print(f"CONNECT von {address[0]}:{address[1]}")

    if mode == "no-connack":
        print("CONNACK wird absichtlich nicht gesendet")
        time.sleep(65)
        return
    if mode == "auth-reject":
        connection.sendall(b"\x20\x02\x00\x05")
        print("MQTT-Anmeldung wurde mit Code 5 abgelehnt")
        return

    connection.sendall(b"\x20\x02\x00\x00")
    while True:
        header, body = receive_packet(connection)
        packet_type = header >> 4
        if packet_type == 14:
            print("DISCONNECT empfangen")
            return
        if packet_type != 3:
            continue
        packet_id = publish_packet_id(header, body)
        print(f"PUBLISH empfangen, Packet-ID {packet_id}")
        if mode == "no-puback":
            print("PUBACK wird absichtlich nicht gesendet")
            time.sleep(65)
            return
        if packet_id is not None:
            connection.sendall(bytes((0x40, 0x02, packet_id >> 8, packet_id & 0xFF)))


def main():
    parser = argparse.ArgumentParser(description="Minimaler MQTT-Fehlerserver für ESP32-Hardwaretests")
    parser.add_argument("--bind", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=1884)
    parser.add_argument(
        "--mode",
        choices=("normal", "no-connack", "auth-reject", "no-puback"),
        required=True,
    )
    args = parser.parse_args()

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((args.bind, args.port))
        server.listen(4)
        print(f"MQTT-Fehlerserver läuft auf {args.bind}:{args.port}, Modus {args.mode}")
        while True:
            connection, address = server.accept()
            with connection:
                try:
                    serve_connection(connection, address, args.mode)
                except (ConnectionError, OSError, ValueError) as error:
                    print(f"Verbindung beendet: {error}")


if __name__ == "__main__":
    main()
