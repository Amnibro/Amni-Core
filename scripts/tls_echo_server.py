import http.server, ssl, sys, socketserver
port = int(sys.argv[1]) if len(sys.argv) > 1 else 8443
cert = sys.argv[2] if len(sys.argv) > 2 else "build/tlsnet/cert.pem"
key = sys.argv[3] if len(sys.argv) > 3 else "build/tlsnet/key.pem"
class H(http.server.BaseHTTPRequestHandler):
    def _echo(self, body):
        out = b'{"echo":' + (body if body else b'null') + b',"server":"amni-tls-echo"}'
        self.send_response(200)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(out)))
        self.send_header('Connection', 'close')
        self.end_headers()
        self.wfile.write(out)
    def do_POST(self):
        n = int(self.headers.get('Content-Length', 0) or 0)
        self._echo(self.rfile.read(n) if n else b'')
    def _big(self, n):
        head = b'{"size":%d,"pad":"' % n
        tail = b'"}'
        fill = n - len(head) - len(tail)
        out = head + (b'a' * (fill if fill > 0 else 0)) + tail
        self.send_response(200)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(out)))
        self.send_header('Connection', 'close')
        self.end_headers()
        self.wfile.write(out)
    def _stream(self):
        self.send_response(200)
        self.send_header('Content-Type', 'text/event-stream')
        self.send_header('Connection', 'close')
        self.end_headers()
        self.wfile.write(b'data: {"type":"message_start"}\n\n')
        for i in range(1, 6):
            self.wfile.write(b'data: {"type":"content_block_delta","seq":%d,"delta":{"text":"part%d"}}\n\n' % (i, i))
        self.wfile.write(b'data: {"type":"message_stop"}\n\n')
        self.wfile.flush()
    def do_GET(self):
        self._stream() if self.path.startswith('/stream') else self._big(100000) if self.path.startswith('/big') else self._echo(b'"GET ok"')
    def log_message(self, *a):
        sys.stderr.write("[tls-echo] %s %s\n" % (self.command, self.path))
ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
ctx.minimum_version = ssl.TLSVersion.TLSv1_3
ctx.load_cert_chain(cert, key)
class TS(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
httpd = TS(('127.0.0.1', port), H)
httpd.socket = ctx.wrap_socket(httpd.socket, server_side=True)
sys.stderr.write("[tls-echo] listening on 127.0.0.1:%d (TLS 1.3)\n" % port)
httpd.serve_forever()
