"""MIT. Integration tests exercise the same C server/core used by the PS5 build."""
import copy
import http.client
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import tempfile
import time
import unittest
import urllib.error
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / 'build' / ('offline-store.exe' if os.name == 'nt' else 'offline-store')
CORE = ROOT / 'build' / ('core-tests.exe' if os.name == 'nt' else 'core-tests')
BASE = json.loads((ROOT / 'catalog.json').read_text(encoding='utf-8'))

class CoreTests(unittest.TestCase):
    def test_c_core(self):
        subprocess.run([CORE], check=True, capture_output=True)

    def test_host_diagnostic_is_honest(self):
        with tempfile.TemporaryDirectory() as folder:
            p = subprocess.run([EXE, '--root', folder, '--diagnostic'], capture_output=True, check=True)
            d = json.loads(p.stdout)
            self.assertFalse(d['physical_ps5_verified'])
            self.assertFalse(d['game_integration'])
            self.assertFalse(d['process_scan_ok'])
            self.assertEqual(d['entitlements'], 'not_queried')

class CatalogTests(unittest.TestCase):
    def check(self, data):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'catalog.json'
            path.write_bytes(data if isinstance(data, bytes) else json.dumps(data).encode())
            return subprocess.run([EXE, '--root', folder, '--check-catalog'], capture_output=True).returncode

    def test_reference_snapshot_and_community_pack(self):
        self.assertEqual(self.check(BASE), 0)
        self.assertEqual(len(BASE['items']), 28)

    def test_empty_catalog(self):
        data = copy.deepcopy(BASE); data['items'] = []
        self.assertEqual(self.check(data), 0)

    def test_reject_version_and_title_mismatch(self):
        for key, value in [('game_version', '01.002.002'), ('title_id', 'PPSA00000'), ('schema_version', 2)]:
            with self.subTest(key=key):
                data = copy.deepcopy(BASE); data[key] = value
                self.assertEqual(self.check(data), 1)

    def test_reject_bad_items(self):
        for key, value in [('access','owned'), ('id','../unsafe'), ('category','anything'), ('origin','partner'), ('name','x'*201)]:
            with self.subTest(key=key):
                data = copy.deepcopy(BASE); data['items'][0][key] = value
                self.assertEqual(self.check(data), 1)
        data = copy.deepcopy(BASE); del data['items'][0]['source']
        self.assertEqual(self.check(data), 1)
        data = copy.deepcopy(BASE); data['items'][-1]['license'] = 'proprietary'
        self.assertEqual(self.check(data), 1)

    def test_reject_duplicates_limits_and_truncation(self):
        data = copy.deepcopy(BASE); data['items'].append(data['items'][0])
        self.assertEqual(self.check(data), 1)
        data = copy.deepcopy(BASE); data['items'] *= 10
        self.assertEqual(self.check(data), 1)
        for data in [b'{}\0', b'{', b'{"schema_version":1,"schema_version":1}', b' '*262145]:
            self.assertEqual(self.check(data), 1)

class ServerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(); self.folder = Path(self.temp.name)
        shutil.copy(ROOT / 'catalog.json', self.folder)
        with socket.socket() as s:
            s.bind(('127.0.0.1', 0)); self.port = s.getsockname()[1]
        self.config = self.folder / 'config.ini'
        self.write_config()
        self.log = open(self.folder/'test-stderr.log', 'wb')
        self.process = subprocess.Popen([EXE,'--root',self.folder], stdout=self.log, stderr=self.log)
        for _ in range(100):
            if self.process.poll() is not None:
                self.fail('server exited: '+(self.folder/'test-stderr.log').read_text())
            try:
                with socket.create_connection(('127.0.0.1',self.port),timeout=.1): break
            except OSError: time.sleep(.03)
        else: self.fail('server failed to start')

    def write_config(self, demo=1, enabled=1):
        temp = self.folder/'config.new'
        temp.write_text(f'enabled={enabled}\ndemo={demo}\nallow_lan=0\nport={self.port}\n')
        os.replace(temp,self.config)

    def tearDown(self):
        (self.folder/'STOP').touch()
        try: self.process.wait(timeout=8)
        except subprocess.TimeoutExpired:
            self.process.terminate(); self.process.wait(timeout=5)
        self.log.close(); self.temp.cleanup()

    def get(self, path, method='GET'):
        conn=http.client.HTTPConnection('127.0.0.1',self.port,timeout=5)
        conn.request(method,path); r=conn.getresponse(); data=r.read(); status=r.status; headers=dict(r.getheaders()); conn.close()
        return status,data,headers

    def test_ui_status_and_catalog(self):
        status,body,headers=self.get('/')
        self.assertEqual(status,200); self.assertIn(b'CAT',body.upper())
        self.assertIn('Content-Security-Policy',headers)
        self.assertEqual(json.loads(self.get('/api/catalog')[1]),BASE)
        d=json.loads(self.get('/api/status')[1]); self.assertTrue(d['demo']); self.assertFalse(d['game_integration'])

    def test_no_write_or_arbitrary_file_endpoints(self):
        for path in ['/config.ini','/../config.ini','/%2e%2e/config.ini','/api/catalog?file=/etc/passwd']:
            self.assertEqual(self.get(path)[0],404)
        self.assertEqual(self.get('/api/catalog','POST')[0],405)

    def test_duplicate_guard_across_roots(self):
        with tempfile.TemporaryDirectory() as other:
            p=subprocess.run([EXE,'--root',other],capture_output=True,timeout=5)
            self.assertEqual(p.returncode,3)
            self.assertIn(b'instance guard',p.stderr)
            self.assertFalse((Path(other)/'config.ini').exists())

    def test_bad_catalog_fails_closed_and_recovers(self):
        (self.folder/'catalog.json').write_text('{bad')
        status,data,_=self.get('/api/catalog')
        self.assertEqual(status,503); self.assertIn('error',json.loads(data))
        shutil.copy(ROOT/'catalog.json',self.folder)
        self.assertEqual(self.get('/api/catalog')[0],200)

    def test_reload_demo_and_disabled_configuration(self):
        self.write_config(demo=0)
        for _ in range(30):
            if not json.loads(self.get('/api/status')[1])['demo']: break
            time.sleep(.1)
        else: self.fail('demo did not reload')
        self.write_config(enabled=0)
        self.assertEqual(self.process.wait(timeout=5),0)

    def test_invalid_config_stops(self):
        self.config.write_text('demo=banana\n')
        self.assertEqual(self.process.wait(timeout=5),1)

    def test_disable_marker_stops_and_lock_released(self):
        (self.folder/'DISABLE').touch()
        self.assertEqual(self.process.wait(timeout=5),0)
        p=subprocess.run([EXE,'--root',self.folder],capture_output=True,timeout=5)
        self.assertEqual(p.returncode,0)
        self.assertIn(b'disabled',p.stderr)

    def test_fragmented_request_and_invalid_headers(self):
        with socket.create_connection(('127.0.0.1',self.port),timeout=5) as s:
            s.sendall(b'GET /api/'); time.sleep(.02); s.sendall(b'status HTTP/1.1\r\nHost: localhost\r\n\r\n')
            data=b''
            while chunk:=s.recv(4096): data+=chunk
        self.assertIn(b'200 OK',data)
        for request in [b'GET / HTTP/1.1\0\r\n\r\n',b'GET / BAD\r\n\r\n',b'x'*4096]:
            with socket.create_connection(('127.0.0.1',self.port),timeout=5) as s:
                s.sendall(request); self.assertIn(b'400 Bad Request',s.recv(4096))

class ConfigPersistenceTests(unittest.TestCase):
    def test_create_replace_and_disable(self):
        with tempfile.TemporaryDirectory() as folder:
            for value in [0,1,0]:
                subprocess.run([EXE,'--root',folder,'--set-demo',str(value)],check=True,capture_output=True)
                self.assertIn(f'demo={value}',(Path(folder)/'config.ini').read_text())
            (Path(folder)/'DISABLE').touch()
            p=subprocess.run([EXE,'--root',folder],capture_output=True,timeout=5)
            self.assertEqual(p.returncode,0)

if __name__ == '__main__': unittest.main()
