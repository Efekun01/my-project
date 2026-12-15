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

            with urlopen(base + '/api/state') as r:
                self.assertEqual(r.headers.get('Access-Control-Allow-Origin'), '*')
                state = json.load(r)
                self.assertIn('node-paper-1', state['devices'])
                self.assertIn('node-soap-1', state['devices'])
                self.assertEqual(state['devices']['node-paper-1']['level_percent'], 75)
                soap_init = state['devices']['node-soap-1']
                self.assertEqual(soap_init['sensor_type'], 'dual_vl53l0x_xkc')
                self.assertEqual(soap_init['distance_mm'], 121)
                self.assertTrue(soap_init['liquid_detected'])
                self.assertEqual(soap_init['level_percent'], 15)

            d.set_distance(100, 'paper')
            d.set_liquid(False, 'soap')

            with urlopen(base + '/api/state') as r:
                state = json.load(r)
                self.assertEqual(state['devices']['node-paper-1']['level_percent'], 50)
                soap = state['devices']['node-soap-1']
                self.assertEqual(soap['sensor_type'], 'dual_vl53l0x_xkc')
                self.assertFalse(soap['liquid_detected'])
                self.assertTrue(soap['liquid_override'])
                self.assertEqual(soap['distance_mm'], 121)
                self.assertEqual(soap['level_percent'], 0)
                self.assertEqual(soap['status'], 'EMPTY')

            d.set_liquid(True, 'soap')
            d.set_distance(120, 'soap')
            with urlopen(base + '/soap/api/reading') as r:
                soap_vl = json.load(r)
                self.assertEqual(soap_vl['device_id'], 'node-soap-1')
                self.assertEqual(soap_vl['sensor_type'], 'dual_vl53l0x_xkc')
                self.assertEqual(soap_vl['distance_mm'], 120)
                self.assertTrue(soap_vl['liquid_detected'])
                self.assertEqual(soap_vl['level_percent'], 17)

            d.set_distance(-1, 'soap')
            with urlopen(base + '/soap/api/reading') as r:
                soap_fallback = json.load(r)
                self.assertFalse(soap_fallback['vl53l0x_valid'])
                self.assertIsNone(soap_fallback['distance_mm'])
                self.assertTrue(soap_fallback['liquid_valid'])
                self.assertTrue(soap_fallback['liquid_detected'])
                self.assertEqual(soap_fallback['level_percent'], 100)
                self.assertEqual(soap_fallback['status'], 'FULL')

            with urlopen(base + '/api/reading') as r:
                self.assertEqual(json.load(r)['level_percent'], 50)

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
                    'sensor_type': 'vl53l0x',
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
                    'sensor_type': 'dual_vl53l0x_xkc',
                    'item': 'SIVI SABUNLUK',
                    'location': 'A Blok / Sabunluk',
                    'liquid_detected': False,
                    'liquid_valid': True,
                    'distance_mm': 125,
                    'vl53l0x_valid': True,
                    'liquid_override': True,
                    'status': 'EMPTY',
                    'is_empty': True,
                    'level_percent': 0,
                    'sensor_valid': True,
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
                    soap = state['devices']['node-sabun-2']
                    self.assertEqual(soap['category'], 'soap')
                    self.assertEqual(soap['sensor_type'], 'dual_vl53l0x_xkc')
                    self.assertEqual(soap['distance_mm'], 125)
                    self.assertFalse(soap['liquid_detected'])
                    self.assertTrue(soap['liquid_override'])

                opt_req = Request(base + '/api/push', method='OPTIONS')
                with urlopen(opt_req) as r:
                    self.assertEqual(r.status, 204)

                # Confirm persistence across StateStore reload.
                reloaded = server.StateStore(state_path).snapshot()
                self.assertIn('node-paper-2', reloaded['devices'])
                self.assertIn('node-sabun-2', reloaded['devices'])
                self.assertFalse(reloaded['devices']['node-sabun-2']['liquid_detected'])
            finally:
                srv.shutdown()
                srv.server_close()
                t.join()

    def test_dashboard_header_and_source_in_sync(self):
        html = (ROOT / 'dashboard.html').read_text(encoding='utf-8')
        header = (ROOT / 'SmartCampusLocal' / 'dashboard.h').read_text(encoding='utf-8')
        cpp = (ROOT / 'SmartCampusLocal' / 'dashboard.cpp').read_text(encoding='utf-8')

        expected_header = (
            '#pragma once\n'
            '#include <Arduino.h>\n\n'
            'extern const char DASHBOARD_HTML[] PROGMEM;\n'
        )
        expected_cpp = (
            '#include "dashboard.h"\n\n'
            'const char DASHBOARD_HTML[] PROGMEM = R"CAMPUS_HTML('
            + html
            + ')CAMPUS_HTML";\n'
        )
        self.assertEqual(header, expected_header)
        self.assertEqual(cpp, expected_cpp)


if __name__ == '__main__':
    unittest.main()
