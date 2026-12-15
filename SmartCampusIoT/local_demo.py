"""Offline V2 fleet & single-node dashboard demo: Python 3.10+, standard library only."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import argparse
import json
import threading
import time
from urllib.parse import parse_qs, urlsplit

ROOT = Path(__file__).resolve().parent
FULL, EMPTY = 70, 130


def reading(distance):
    """Classify distance (mm) into (status, level_percent)."""
    if distance is None or distance < 0:
        return 'MEASURING', None
    if distance <= FULL:
        return 'FULL', 100
    if distance >= EMPTY:
        return 'EMPTY', 0
    return 'MEDIUM', ((EMPTY - distance) * 100 + (EMPTY - FULL) // 2) // (EMPTY - FULL)


def fuse_dual(distance, liquid_detected):
    """Fuse VL53L0X distance and XKC-Y25-V state, matching C++ fuseSoapSensors()."""
    vl_valid = distance is not None and distance >= 0
    liq_valid = liquid_detected is not None
    if vl_valid and liq_valid:
        if not liquid_detected:
            vl_status, _ = reading(distance)
            return 'EMPTY', 0, (vl_status != 'EMPTY')
        vl_status, vl_pct = reading(distance)
        if vl_status == 'EMPTY' or vl_pct < 10:
            return 'MEDIUM', 10, True
        return vl_status, vl_pct, False
    if vl_valid:
        vl_status, vl_pct = reading(distance)
        return vl_status, vl_pct, False
    if liq_valid:
        return ('FULL' if liquid_detected else 'EMPTY'), (100 if liquid_detected else 0), False
    return 'MEASURING', None, False


class NodeState:
    """In-memory state for a simulated V2 Deep-Sleep ESP32 station."""

    def __init__(
        self,
        device_id,
        category,
        item,
        location,
        distance,
        sleep_minutes,
        ip,
        sensor_type='vl53l0x',
        liquid_detected=True,
    ):
        self.device_id = device_id
        self.category = category
        self.device = device_id
        self.item = item
        self.location = location
        self.sensor_type = sensor_type
        self.distance = distance
        self.liquid_detected = liquid_detected
        self.sleep_minutes = sleep_minutes
        self.ip = ip
        self.started = time.monotonic()
        self.wifi = True
        self.pending = 0
        if sensor_type == 'dual_vl53l0x_xkc':
            self.confirmed_empty = (fuse_dual(distance, liquid_detected)[0] == 'EMPTY')
        elif sensor_type == 'liquid_noncontact':
            self.confirmed_empty = not liquid_detected
        else:
            self.confirmed_empty = (distance is not None and distance >= EMPTY)
        self.last_valid = self.started
        self.sequence = 1
        self.received_at = int(time.time() * 1000)


class Demo:
    """Thread-safe fleet state container compatible with V2 /api/state and legacy /api/reading."""

    def __init__(self):
        self.lock = threading.Lock()
        self.nodes = {
            'paper': NodeState(
                device_id='node-paper-1',
                category='paper',
                item='TUVALET KAĞIDI',
                location='Mühendislik Fakültesi / Tuvalet Kağıdı (demo)',
                distance=85,
                sleep_minutes=15,
                ip='192.168.1.201',
                sensor_type='vl53l0x',
            ),
            'soap': NodeState(
                device_id='node-soap-1',
                category='soap',
                item='SIVI SABUNLUK',
                location='Mühendislik Fakültesi / Sıvı Sabunluk (demo)',
                distance=121,
                sleep_minutes=30,
                ip='192.168.1.202',
                sensor_type='dual_vl53l0x_xkc',
                liquid_detected=True,
            ),
        }
        self.extra_devices = {}

    def _get_node(self, node):
        if node not in self.nodes:
            raise ValueError(f"Bilinmeyen düğüm: {node} ('paper' veya 'soap' olmalı).")
        return self.nodes[node]

    def set_distance(self, value, node='paper'):
        if value < -1 or value > 1999:
            raise ValueError('Mesafe -1 veya 0–1999 mm olmalı.')
        with self.lock:
            st = self._get_node(node)
            if st.sensor_type == 'dual_vl53l0x_xkc':
                st.distance = None if value < 0 else value
                s, pct, _ = fuse_dual(st.distance, st.liquid_detected)
                valid = pct is not None
                empty = (s == 'EMPTY')
            else:
                st.sensor_type = 'vl53l0x'
                st.distance = value
                valid = (value >= 0)
                empty = (value >= EMPTY)
            st.sequence += 1
            st.received_at = int(time.time() * 1000)
            if valid and empty != st.confirmed_empty:
                if not st.wifi:
                    st.pending += 1
                st.confirmed_empty = empty

    def set_liquid(self, detected, node='soap'):
        with self.lock:
            st = self._get_node(node)
            if st.sensor_type == 'dual_vl53l0x_xkc':
                st.liquid_detected = None if detected is None else bool(detected)
                s, pct, _ = fuse_dual(st.distance, st.liquid_detected)
                valid = pct is not None
                empty = (s == 'EMPTY')
            else:
                st.sensor_type = 'liquid_noncontact'
                st.liquid_detected = bool(detected)
                st.distance = None
                valid = True
                empty = not st.liquid_detected
            st.sequence += 1
            st.received_at = int(time.time() * 1000)
            if valid and empty != st.confirmed_empty:
                if not st.wifi:
                    st.pending += 1
                st.confirmed_empty = empty

    def set_wifi(self, connected, node='paper'):
        with self.lock:
            st = self._get_node(node)
            st.wifi = connected
            st.sequence += 1
            if connected:
                st.pending = 0
                st.received_at = int(time.time() * 1000)
            else:
                overdue_sec = (st.sleep_minutes + 5) * 60
                st.received_at = int((time.time() - overdue_sec) * 1000)

    def push_device(self, payload):
        if not isinstance(payload, dict):
            raise ValueError('JSON nesnesi bekleniyor.')
        entry = dict(payload)
        entry['received_at'] = int(time.time() * 1000)
        dev_id = str(
            entry.get('device_id') or entry.get('device') or entry.get('ip') or 'unknown'
        ).strip() or 'unknown'
        entry['device_id'] = dev_id
        if not entry.get('category'):
            hint = (dev_id + ' ' + str(entry.get('item', ''))).lower()
            entry['category'] = 'soap' if ('soap' in hint or 'sabun' in hint) else 'paper'
        with self.lock:
            self.extra_devices[dev_id] = entry
        return dev_id, entry

    def _build_snapshot_unlocked(self, st, now):
        if st.sensor_type == 'dual_vl53l0x_xkc':
            s, pct, liq_override = fuse_dual(st.distance, st.liquid_detected)
            vl_valid = st.distance is not None and st.distance >= 0
            liq_valid = st.liquid_detected is not None
            if pct is not None:
                st.last_valid = now
            return dict(
                device_id=st.device_id,
                category=st.category,
                sensor_type='dual_vl53l0x_xkc',
                device=st.device,
                item=st.item,
                location=st.location,
                liquid_detected=bool(st.liquid_detected) if liq_valid else False,
                liquid_valid=liq_valid,
                distance_mm=(st.distance if vl_valid else None),
                vl53l0x_valid=vl_valid,
                liquid_override=liq_override,
                status=s,
                is_empty=(s == 'EMPTY'),
                rssi=-56 if st.wifi else None,
                level_percent=pct,
                sensor_valid=(pct is not None),
                full_mm=FULL,
                empty_mm=EMPTY,
                wifi_connected=st.wifi,
                ap_active=True,
                ip=st.ip,
                telegram_state='DEMO',
                pending=st.pending,
                dropped=0,
                uptime_s=int(now - st.started),
                sequence=st.sequence,
                sleep_minutes=st.sleep_minutes,
                received_at=st.received_at,
                sample_age_ms=int((now - st.last_valid) * 1000),
            )

        if st.sensor_type == 'liquid_noncontact':
            s = 'FULL' if st.liquid_detected else 'EMPTY'
            pct = 100 if st.liquid_detected else 0
            st.last_valid = now
            snap = dict(
                device_id=st.device_id,
                category=st.category,
                sensor_type='liquid_noncontact',
                device=st.device,
                item=st.item,
                location=st.location,
                liquid_detected=st.liquid_detected,
                distance_mm=None,
                status=s,
                is_empty=(not st.liquid_detected),
                rssi=-56 if st.wifi else None,
                level_percent=pct,
                sensor_valid=True,
                full_mm=FULL,
                empty_mm=EMPTY,
                wifi_connected=st.wifi,
                ap_active=True,
                ip=st.ip,
                telegram_state='DEMO',
                pending=st.pending,
                dropped=0,
                uptime_s=int(now - st.started),
                sequence=st.sequence,
                sleep_minutes=st.sleep_minutes,
                received_at=st.received_at,
                sample_age_ms=int((now - st.last_valid) * 1000),
            )
            return snap

        s, pct = reading(st.distance)
        if pct is not None:
            st.last_valid = now
        return dict(
            device_id=st.device_id,
            category=st.category,
            sensor_type='vl53l0x',
            device=st.device,
            item=st.item,
            location=st.location,
            distance_mm=st.distance,
            status=s,
            is_empty=s == 'EMPTY',
            rssi=-56 if st.wifi else None,
            level_percent=pct,
            sensor_valid=pct is not None,
            full_mm=FULL,
            empty_mm=EMPTY,
            wifi_connected=st.wifi,
            ap_active=True,
            ip=st.ip,
            telegram_state='DEMO',
            pending=st.pending,
            dropped=0,
            uptime_s=int(now - st.started),
            sequence=st.sequence,
            sleep_minutes=st.sleep_minutes,
            received_at=st.received_at,
            sample_age_ms=int((now - st.last_valid) * 1000),
        )

    def snapshot(self, node='paper'):
        with self.lock:
            st = self._get_node(node)
            return self._build_snapshot_unlocked(st, time.monotonic())

    def fleet_state(self):
        with self.lock:
            now = time.monotonic()
            devices = {}
            for st in self.nodes.values():
                devices[st.device_id] = self._build_snapshot_unlocked(st, now)
            for dev_id, entry in self.extra_devices.items():
                devices[dev_id] = dict(entry)
            return {'devices': devices}


def make_server(demo, host='127.0.0.1', port=8080):
    """Create the local HTTP server serving the V2 dashboard and demo endpoints."""
    class Handler(BaseHTTPRequestHandler):
        def _send_cors(self):
            self.send_header('Access-Control-Allow-Origin', '*')
            self.send_header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS')
            self.send_header('Access-Control-Allow-Headers', 'Content-Type')

        def do_OPTIONS(self):
            path = urlsplit(self.path).path
            if path in ('/api/state', '/api/push', '/api/reading', '/soap/api/reading'):
                self.send_response(204)
                self._send_cors()
                self.end_headers()
            else:
                self.send_error(404)

        def do_GET(self):
            parsed = urlsplit(self.path)
            path = parsed.path
            cors = False
            if path in ('/', '/index.html'):
                body = (ROOT / 'dashboard.html').read_bytes()
                kind = 'text/html; charset=utf-8'
            elif path == '/api/state':
                body = json.dumps(demo.fleet_state(), ensure_ascii=False).encode('utf-8')
                kind = 'application/json; charset=utf-8'
                cors = True
            elif path == '/api/reading':
                node = parse_qs(parsed.query).get('node', ['paper'])[0]
                if node not in ('paper', 'soap'):
                    self.send_error(404)
                    return
                body = json.dumps(demo.snapshot(node), ensure_ascii=False).encode('utf-8')
                kind = 'application/json; charset=utf-8'
                cors = True
            elif path == '/soap/api/reading':
                body = json.dumps(demo.snapshot('soap'), ensure_ascii=False).encode('utf-8')
                kind = 'application/json; charset=utf-8'
                cors = True
            else:
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header('Content-Type', kind)
            self.send_header('Cache-Control', 'no-store')
            if cors:
                self._send_cors()
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_POST(self):
            path = urlsplit(self.path).path
            if path != '/api/push':
                self.send_error(404)
                return
            try:
                length = int(self.headers.get('Content-Length', 0))
            except ValueError:
                length = 0
            raw = self.rfile.read(max(0, length)).decode('utf-8', errors='ignore')
            try:
                demo.push_device(json.loads(raw))
                body = b'{"ok":true}'
                self.send_response(200)
                self.send_header('Content-Type', 'application/json')
                self._send_cors()
                self.send_header('Content-Length', str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            except Exception as exc:
                err_body = str(exc).encode('utf-8')
                self.send_response(400)
                self._send_cors()
                self.send_header('Content-Length', str(len(err_body)))
                self.end_headers()
                self.wfile.write(err_body)

        def log_message(self, *args):
            pass

    return ThreadingHTTPServer((host, port), Handler)


def _apply_cli_command(demo, parts):
    if parts == ['5']:
        print(json.dumps(demo.fleet_state(), ensure_ascii=False, indent=2))
        return

    if parts[0] in ('paper', 'soap'):
        target, cmd = parts[0], parts[1:]
        if not cmd:
            print('Geçersiz komut.')
            return
    else:
        target, cmd = 'paper', parts

    if len(cmd) == 2 and cmd[0] == 'd':
        demo.set_distance(int(cmd[1]), target)
    elif len(cmd) == 2 and cmd[0] == 'p':
        p = int(cmd[1])
        if not 0 <= p <= 100:
            raise ValueError('Yüzde 0–100 olmalı.')
        demo.set_distance(round(EMPTY - p * (EMPTY - FULL) / 100), target)
    elif len(cmd) == 2 and cmd[0] == 'liquid' and cmd[1] in ('on', 'off'):
        demo.set_liquid(cmd[1] == 'on', target)
    elif cmd == ['error']:
        demo.set_distance(-1, target)
    elif cmd == ['offline']:
        demo.set_wifi(False, target)
    elif cmd == ['online']:
        demo.set_wifi(True, target)
    elif cmd == ['5']:
        print(json.dumps(demo.snapshot(target), ensure_ascii=False, indent=2))
    else:
        print('Geçersiz komut.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--host', default='127.0.0.1', help='Use 0.0.0.0 to test from your phone on a trusted LAN')
    parser.add_argument('--port', type=int, default=8080)
    args = parser.parse_args()
    demo = Demo()
    server = make_server(demo, args.host, args.port)
    worker = threading.Thread(target=server.serve_forever, daemon=True)
    worker.start()
    print(f'Panel: http://{args.host}:{args.port}  |  Simülasyon; gerçek Telegram mesajı gönderilmez.')
    print('Komutlar (varsayılan: paper; sabunluk için "soap ..." öneki kullanın):')
    print('  d 100 | p 25 | liquid on/off | error | offline | online | 5 (JSON) | 0 (çıkış)')
    print('  Örnek: soap liquid off   |   soap liquid on   |   soap d 120   |   paper 5')
    try:
        while True:
            parts = input('Komut: ').strip().lower().split()
            if not parts:
                continue
            if parts == ['0']:
                break
            try:
                _apply_cli_command(demo, parts)
            except ValueError as exc:
                print(exc)
    except (EOFError, KeyboardInterrupt):
        pass
    finally:
        server.shutdown()
        server.server_close()
        worker.join()


if __name__ == '__main__':
    main()
