"""Local display for the C++ Treasury replay."""
import json
from http.server import BaseHTTPRequestHandler, HTTPServer
from threading import Thread
from run import ROOT, run

output = ROOT / 'output/dashboard'
snapshot = output / 'dashboard.csv'
state = 'Ready'


def replay():
    global state
    try:
        run(1200, ROOT / 'data/dashboard', output, 26200, 160)
        state = 'Complete'
    except Exception as exc:
        print(exc, flush=True)
        state = 'Failed'


class Handler(BaseHTTPRequestHandler):
    def respond(self, body, mime='application/json'):
        self.send_response(200)
        self.send_header('Content-Type', mime)
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == '/':
            self.respond((ROOT / 'web/index.html').read_bytes(), 'text/html; charset=utf-8')
        elif self.path == '/state':
            data = snapshot.read_text() if state != 'Ready' and snapshot.exists() else ''
            self.respond(json.dumps(dict(status=state, data=data)).encode())
        else:
            self.send_error(404)

    def do_POST(self):
        global state
        if self.path != '/start' or self.headers.get('Origin') != 'http://127.0.0.1:8080':
            return self.send_error(403)
        if state != 'Running':
            snapshot.unlink(missing_ok=True)
            state = 'Running'
            Thread(target=replay).start()
        self.respond(b'{}')

    def log_message(self, *args):
        pass


if __name__ == '__main__':
    with HTTPServer(('127.0.0.1', 8080), Handler) as server:
        print('Open http://127.0.0.1:8080 and select Start replay', flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
