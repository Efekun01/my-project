"""Central multi-node Smart Campus HTTP server with JSON persistence and CORS."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import argparse
import json
import threading
import time
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parent
DEFAULT_STATE_FILE = ROOT / "campus_state.json"


class StateStore:
    """Thread-safe JSON-backed state store for discovered ESP32 sensor nodes."""

    def __init__(self, state_file=DEFAULT_STATE_FILE):
        self.state_file = Path(state_file)
        self.lock = threading.Lock()
        self.state = self._load()

    def _load(self):
        if self.state_file.exists():
            try:
                data = json.loads(self.state_file.read_text(encoding="utf-8"))
                if isinstance(data, dict) and isinstance(data.get("devices"), dict):
                    return data
            except Exception:
                pass
        return {"devices": {}}

    def _save(self):
        self.state_file.write_text(
            json.dumps(self.state, ensure_ascii=False, indent=2),
            encoding="utf-8",
        )

    def snapshot(self):
        with self.lock:
            return json.loads(json.dumps(self.state, ensure_ascii=False))

    def record_push(self, data):
        if not isinstance(data, dict):
            raise ValueError("JSON payload must be an object.")
        entry = dict(data)
        entry["received_at"] = int(time.time() * 1000)

        dev_id = str(
            entry.get("device_id") or entry.get("device") or entry.get("ip") or "unknown"
        ).strip()
        if not dev_id:
            dev_id = "unknown"
        entry["device_id"] = dev_id

        if not entry.get("category"):
            hint = (dev_id + " " + str(entry.get("item", ""))).lower()
            entry["category"] = "soap" if ("soap" in hint or "sabun" in hint) else "paper"

        with self.lock:
            self.state["devices"][dev_id] = entry
            self._save()
            count = len(self.state["devices"])

        return dev_id, entry, count


def make_server(store, host="0.0.0.0", port=8080, quiet=False):
    """Create the multi-threaded HTTP server serving dashboard.html and fleet APIs."""

    class CampusHandler(BaseHTTPRequestHandler):
        def _send_cors(self):
            self.send_header("Access-Control-Allow-Origin", "*")
            self.send_header("Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS")
            self.send_header("Access-Control-Allow-Headers", "Content-Type")

        def do_OPTIONS(self):
            self.send_response(204)
            self._send_cors()
            self.end_headers()

        def do_GET(self):
            path = urlsplit(self.path).path
            if path in ("/", "/index.html"):
                dash_path = ROOT / "dashboard.html"
                if not dash_path.exists():
                    self.send_response(404)
                    self.end_headers()
                    self.wfile.write(b"dashboard.html bulunamadi")
                    return
                body = dash_path.read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Cache-Control", "no-store")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            elif path == "/api/state":
                body = json.dumps(store.snapshot(), ensure_ascii=False).encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "application/json; charset=utf-8")
                self.send_header("Cache-Control", "no-store")
                self._send_cors()
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            else:
                self.send_response(404)
                self.end_headers()

        def do_POST(self):
            path = urlsplit(self.path).path
            if path != "/api/push":
                self.send_response(404)
                self.end_headers()
                return

            try:
                length = int(self.headers.get("Content-Length", 0))
            except ValueError:
                length = 0
            raw = self.rfile.read(max(0, length)).decode("utf-8", errors="ignore")
            try:
                data = json.loads(raw)
                dev_id, entry, count = store.record_push(data)
                if not quiet:
                    print(
                        f"[{count} Cihaz] {dev_id} ({entry.get('location', '-')}) "
                        f"-> %{entry.get('level_percent')} ({entry.get('distance_mm')} mm)"
                    )
                body = b'{"ok":true}'
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self._send_cors()
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            except Exception as exc:
                err_body = str(exc).encode("utf-8")
                self.send_response(400)
                self._send_cors()
                self.send_header("Content-Length", str(len(err_body)))
                self.end_headers()
                self.wfile.write(err_body)

        def log_message(self, format, *args):
            if not quiet and args and "POST" in str(args[0]):
                super().log_message(format, *args)

    return ThreadingHTTPServer((host, port), CampusHandler)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--state-file", default=str(DEFAULT_STATE_FILE))
    args = parser.parse_args()

    store = StateStore(args.state_file)
    server = make_server(store, host=args.host, port=args.port)
    print(f"Smart Campus Çoklu Düğüm Sunucusu Başlatıldı -> http://localhost:{args.port}")
    print(f"Kayıtlı cihaz sayısı: {len(store.snapshot()['devices'])}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.shutdown()
        server.server_close()


if __name__ == "__main__":
    main()
