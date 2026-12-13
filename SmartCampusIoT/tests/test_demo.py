import json
import sys
import tempfile
import threading
import unittest
from pathlib import Path
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import local_demo
import server


class DemoAndFleetTests(unittest.TestCase):
    def test_boundaries(self):
        cases = [
            (-1, 'MEASURING', None),
            (60, 'FULL', 100),
            (70, 'FULL', 100),
            (85, 'MEDIUM', 75),
            (100, 'MEDIUM', 50),
            (115, 'MEDIUM', 25),
            (130, 'EMPTY', 0),
            (150, 'EMPTY', 0),
        ]
        for d, s, p in cases:
            self.assertEqual(local_demo.reading(d), (s, p))

    def test_queue_simulation(self):
        d = local_demo.Demo()
        d.set_wifi(False)
        d.set_distance(130)
        d.set_distance(130)
        self.assertEqual(d.snapshot()['pending'], 1)
        d.set_distance(-1)
        self.assertFalse(d.snapshot()['sensor_valid'])
        d.set_distance(85)
        self.assertEqual(d.snapshot()['pending'], 2)
        d.set_wifi(True)
        self.assertEqual(d.snapshot()['pending'], 0)

    def test_demo_http_and_fleet_state(self):
        d = local_demo.Demo()
        srv = local_demo.make_server(d, port=0)
        t = threading.Thread(target=srv.serve_forever, daemon=True)
        t.start()
        try:
            base = f'http://127.0.0.1:{srv.server_port}'
            with urlopen(base + '/') as r:
                self.assertIn(b'/api/state', r.read())

            d.set_distance(100, 'paper')
            d.set_distance(120, 'soap')

            with urlopen(base + '/api/state') as r:
                self.assertEqual(r.headers.get('Access-Control-Allow-Origin'), '*')
                state = json.load(r)
                self.assertIn('node-paper-1', state['devices'])
                self.assertIn('node-soap-1', state['devices'])
                self.assertEqual(state['devices']['node-paper-1']['level_percent'], 50)
                self.assertEqual(state['devices']['node-soap-1']['distance_mm'], 120)

            with urlopen(base + '/api/reading') as r:
                self.assertEqual(json.load(r)['level_percent'], 50)

            with urlopen(base + '/soap/api/reading') as r:
                self.assertEqual(json.load(r)['device_id'], 'node-soap-1')

            req = Request(base + '/api/state', method='OPTIONS')
            with urlopen(req) as r:
                self.assertEqual(r.status, 204)
                self.assertEqual(r.headers.get('Access-Control-Allow-Origin'), '*')
        finally:
            srv.shutdown()
            srv.server_close()
            t.join()

    def test_central_server_push_autodiscovery_and_persistence(self):
        with tempfile.TemporaryDirectory() as tmp:
            state_path = Path(tmp) / 'campus_state.json'
            store = server.StateStore(state_path)
            srv = server.make_server(store, host='127.0.0.1', port=0, quiet=True)
            t = threading.Thread(target=srv.serve_forever, daemon=True)
            t.start()
            try:
                base = f'http://127.0.0.1:{srv.server_port}'

                paper_payload = json.dumps({
                    'device_id': 'node-paper-2',
                    'item': 'TUVALET KAĞIDI',
                    'location': 'A Blok / Zemin Kat',
                    'distance_mm': 85,
                    'status': 'MEDIUM',
                    'level_percent': 75,
                    'sleep_minutes': 15,
                }).encode('utf-8')
                req1 = Request(
                    base + '/api/push',
                    data=paper_payload,
                    headers={'Content-Type': 'application/json'},
                    method='POST',
                )
                with urlopen(req1) as r:
                    self.assertEqual(r.status, 200)
                    self.assertEqual(json.load(r), {'ok': True})

                soap_payload = json.dumps({
                    'device_id': 'node-sabun-2',
                    'item': 'SIVI SABUNLUK',
                    'location': 'A Blok / Sabunluk',
                    'distance_mm': 130,
                    'status': 'EMPTY',
                    'level_percent': 0,
                }).encode('utf-8')
                req2 = Request(
                    base + '/api/push',
                    data=soap_payload,
                    headers={'Content-Type': 'application/json'},
                    method='POST',
                )
                with urlopen(req2) as r:
                    self.assertEqual(r.status, 200)

                with urlopen(base + '/api/state') as r:
                    self.assertEqual(r.headers.get('Access-Control-Allow-Origin'), '*')
                    state = json.load(r)
                    self.assertEqual(state['devices']['node-paper-2']['category'], 'paper')
                    self.assertEqual(state['devices']['node-sabun-2']['category'], 'soap')

                opt_req = Request(base + '/api/push', method='OPTIONS')
                with urlopen(opt_req) as r:
                    self.assertEqual(r.status, 204)

                # Confirm persistence across StateStore reload.
                reloaded = server.StateStore(state_path).snapshot()
                self.assertIn('node-paper-2', reloaded['devices'])
                self.assertIn('node-sabun-2', reloaded['devices'])
            finally:
                srv.shutdown()
                srv.server_close()
                t.join()

    def test_dashboard_header_in_sync(self):
        html = (ROOT / 'dashboard.html').read_text(encoding='utf-8')
        header = (ROOT / 'SmartCampusLocal' / 'dashboard.h').read_text(encoding='utf-8')
        expected = (
            '#pragma once\n'
            '#include <Arduino.h>\n'
            'static const char DASHBOARD_HTML[] PROGMEM = R"CAMPUS_HTML('
            + html
            + ')CAMPUS_HTML";\n'
        )
        self.assertEqual(header, expected)


if __name__ == '__main__':
    unittest.main()
