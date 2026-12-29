#!/usr/bin/env python3
"""The setup page with a pretend stick behind it: python3 sim/page.py, then http://localhost:8765.
Password "wrongpass" fails, town "Nowhere" is not found, code 0000-0000 is refused, brain "gone" does not answer."""
import http.server, json, pathlib, time, urllib.parse
ROOT = pathlib.Path(__file__).resolve().parent.parent
FILES = {'/': 'main/page.html', '/tokens.css': 'design/tokens.css', '/base.css': 'design/base.css'}
state = {'ssid': '', 'has_pass': False, 'place': '', 'sound': 1, 'claude': 0, 'bright': 2, 'sleep': 60, 'brain': '', 'paired': False}
end = {'step': 'ok', 'found': '', 'sky': 4}
since = 0
class Stick(http.server.BaseHTTPRequestHandler):
    def reply(self, body, kind='application/json'):
        self.send_response(200); self.send_header('Content-Type', kind); self.end_headers(); self.wfile.write(body)
    def do_GET(self):
        if self.path in FILES:
            return self.reply((ROOT / FILES[self.path]).read_bytes(), 'text/css' if self.path.endswith('css') else 'text/html')
        if self.path == '/settings': return self.reply(json.dumps(state).encode())
        if self.path == '/scan': return self.reply(json.dumps([{'ssid': 'Casa', 'open': 0}, {'ssid': 'Café <b>Roma</b>', 'open': 1}]).encode())
        if self.path == '/status': return self.reply(json.dumps(end if time.time() - since > 2 else {'step': 'busy'}).encode())
        self.send_response(302); self.send_header('Location', '/'); self.end_headers()
    def do_POST(self):
        global since
        f = dict(urllib.parse.parse_qsl(self.rfile.read(int(self.headers['Content-Length'])).decode(), keep_blank_values=True))
        print({k: v for k, v in f.items() if k not in ('pass', 'code')})
        bad = 'pass' if f.get('pass') == 'wrongpass' else 'place' if f['place'] == 'Nowhere' else 'brain' if f.get('brain') == 'gone' else 'code' if f.get('code') == '0000-0000' else 'ok'
        end.update(step=bad, found=f['place'])
        state.update(brain=f.get('brain', ''), paired=bool(f.get('brain')) and bad == 'ok')
        state['claude'] = int('claude' in f)
        since = time.time()
        self.reply(b'{}')
    def log_message(self, *a): pass
http.server.ThreadingHTTPServer(('127.0.0.1', 8765), Stick).serve_forever()
