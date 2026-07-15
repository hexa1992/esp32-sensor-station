"""Serve the generated web installer locally for browser verification."""

from __future__ import annotations

import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlsplit


ROOT = Path(__file__).resolve().parent.parent
INDEX = ROOT / "web-installer" / "index.html"
DIST = ROOT / "dist"


class InstallerHandler(BaseHTTPRequestHandler):
    def do_GET(self) -> None:
        request_path = unquote(urlsplit(self.path).path)
        if request_path in ("/", "/index.html"):
            self.send_file(INDEX, "text/html; charset=utf-8")
            return

        filename = request_path.removeprefix("/")
        if not filename or "/" in filename or "\\" in filename:
            self.send_error(404)
            return
        candidate = DIST / filename
        if not candidate.is_file():
            self.send_error(404)
            return

        content_type = "application/octet-stream"
        if candidate.suffix == ".json":
            content_type = "application/json; charset=utf-8"
        elif candidate.suffix == ".txt":
            content_type = "text/plain; charset=utf-8"
        self.send_file(candidate, content_type)

    def send_file(self, path: Path, content_type: str) -> None:
        payload = path.read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(payload)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(payload)

    def log_message(self, format: str, *args) -> None:
        print(f"Installer preview: {format % args}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8766)
    args = parser.parse_args()

    if not INDEX.is_file() or not (DIST / "manifest.json").is_file():
        raise SystemExit("Installer oder dist/manifest.json fehlt; zuerst 'pio run' ausführen")

    server = ThreadingHTTPServer((args.host, args.port), InstallerHandler)
    print(f"Installer preview: http://{args.host}:{args.port}/")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
