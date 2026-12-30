import json
from http.server import BaseHTTPRequestHandler, HTTPServer
from .store import Store
HTML="""<!doctype html><title>babb-pi</title><body style='background:#111;color:#eee;font-family:monospace'><h1>babb-pi</h1><pre id=o></pre><script>fetch('/api/fold').then(r=>r.json()).then(j=>o.textContent=JSON.stringify(j,null,2))</script>"""
class H(BaseHTTPRequestHandler):
    def do_GET(self):
        st=Store()
        if self.path=="/api/fold": body=json.dumps(st.fold()).encode(); ct="application/json"
        elif self.path=="/api/marks": body=json.dumps(st.marks()).encode(); ct="application/json"
        else: body=HTML.encode(); ct="text/html"
        self.send_response(200); self.send_header("Content-Type",ct); self.end_headers(); self.wfile.write(body)
    def log_message(self,*a): pass
def serve(port=8766): print(f"babb-pi http://127.0.0.1:{port}"); HTTPServer(("127.0.0.1",port),H).serve_forever()
