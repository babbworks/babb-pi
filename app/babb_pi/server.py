"""Local browser UI for babb-pi: mirrors and extends the CLI.

One API, two faces: every CLI verb has an HTTP equivalent, and the
browser page is a thin client of that API.

  CLI                     HTTP
  ----------------------  ------------------------------------------
  status                  GET  /api/status
  fold                    GET  /api/fold
  verify                  GET  /api/verify
  devices                 GET  /api/devices
  (marks, browser extra)  GET  /api/marks?limit=N
  money in|out AMT --pair POST /api/money  {dir, amount, pair}
  count UNIT N            POST /api/count  {unit, n}
  task TEXT               POST /api/task   {text}
  note TEXT               POST /api/note   {text}

Writes append hash-chained marks through the same Store the CLI uses;
nothing is edited or erased. Localhost only, stdlib only.
"""
import glob
import json
import math
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

from .store import Store

MAX_BODY = 64 * 1024
PAIRS = ["?", "earned", "spent", "cash", "owe", "owed-me", "things", "mine-in"]


def devices():
    return {
        "serial": sorted(glob.glob("/dev/ttyACM*") + glob.glob("/dev/ttyUSB*")),
        "note": "probe STATUS before trust; foreign ports rejected",
    }


def status(st):
    return {"home": str(st.root), **st.fold(), "verify": st.verify()}


class Refusal(ValueError):
    pass


def _amount(v):
    if isinstance(v, bool) or not isinstance(v, (int, float)):
        raise Refusal("amount must be a number")
    if not math.isfinite(v) or v <= 0:
        raise Refusal("amount must be positive")
    return v


def _text(v, field):
    if not isinstance(v, str) or not v.strip():
        raise Refusal(f"{field} must be non-empty text")
    if len(v) > 2000:
        raise Refusal(f"{field} too long")
    return v.strip()


def apply_post(st, path, body):
    """Perform one write; return the sealed mark. Raises Refusal."""
    if not isinstance(body, dict):
        raise Refusal("body must be a JSON object")
    if path == "/api/money":
        direction = body.get("dir")
        if direction not in ("in", "out"):
            raise Refusal("dir must be 'in' or 'out'")
        pair = body.get("pair", "?")
        if pair not in PAIRS:
            raise Refusal(f"pair must be one of {PAIRS}")
        return st.append("money", {"dir": direction,
                                   "amount": _amount(body.get("amount")),
                                   "pair": pair})
    if path == "/api/count":
        n = body.get("n")
        if isinstance(n, bool) or not isinstance(n, int) or n == 0:
            raise Refusal("n must be a non-zero integer (negative undoes)")
        return st.append("count", {"unit": _text(body.get("unit"), "unit"),
                                   "n": n})
    if path == "/api/task":
        return st.append("task", {"text": _text(body.get("text"), "text")},
                         "planned")
    if path == "/api/note":
        return st.append("note", {"text": _text(body.get("text"), "text")})
    raise Refusal(f"unknown write path {path}")


HTML = r"""<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>babb-pi</title>
<style>
  :root{--bg:#000;--panel:#101216;--ink:#f2f2f2;--muted:#9aa0a6;
        --rule:#2a2e35;--got:#35d05a;--paid:#e5484d;--owe:#f5a524;
        --accent:#4c8dff;--task:#b388ff;--note:#ffd54f}
  *{box-sizing:border-box}
  body{background:var(--bg);color:var(--ink);margin:0 auto;max-width:880px;
       padding:20px 16px 48px;font:15px/1.45 ui-monospace,Menlo,Consolas,monospace}
  header{display:flex;align-items:baseline;gap:14px;border-bottom:1px solid var(--rule);
         padding-bottom:10px}
  h1{font-size:26px;letter-spacing:2px;margin:0}
  h1 .b{color:var(--got)}
  #clock{color:var(--muted);margin-left:auto}
  #verify-badge{border:1px solid var(--rule);border-radius:999px;padding:2px 10px;
                color:var(--muted);font-size:13px}
  #verify-badge.ok{color:var(--got);border-color:var(--got)}
  #verify-badge.bad{color:var(--paid);border-color:var(--paid)}
  section{margin-top:26px}
  h2{font-size:13px;letter-spacing:3px;color:var(--muted);margin:0 0 12px;
     text-transform:uppercase}
  .circles{display:flex;gap:28px;justify-content:center;padding:6px 0 2px}
  .circle{width:150px;height:150px;border-radius:50%;display:flex;flex-direction:column;
          align-items:center;justify-content:center;gap:2px}
  .circle .num{font-size:34px;font-weight:700}
  .circle .cap{font-size:11px;letter-spacing:2px}
  #c-got{background:var(--got);color:#04150a}
  #c-paid{border:10px solid var(--paid);color:var(--ink)}
  .row{display:flex;gap:22px;justify-content:center;color:var(--muted);flex-wrap:wrap}
  .row b{color:var(--ink);font-weight:600}
  .row .owe b{color:var(--owe)}
  form{background:var(--panel);border:1px solid var(--rule);border-radius:10px;
       padding:14px;display:flex;gap:10px;flex-wrap:wrap;align-items:end}
  .forms{display:grid;grid-template-columns:1fr 1fr;gap:14px}
  @media(max-width:640px){.forms{grid-template-columns:1fr}}
  label{display:flex;flex-direction:column;gap:4px;font-size:11px;
        letter-spacing:2px;color:var(--muted);text-transform:uppercase}
  input,select{background:#000;color:var(--ink);border:1px solid var(--rule);
               border-radius:6px;padding:9px 10px;font:inherit;min-width:0}
  input[type=number]{width:110px}
  .grow{flex:1}.grow input{width:100%}
  button{background:#1c1f26;color:var(--ink);border:1px solid var(--rule);
         border-radius:6px;padding:9px 18px;font:inherit;cursor:pointer}
  button:hover{border-color:var(--muted)}
  button.primary{background:var(--got);color:#04150a;border-color:var(--got);font-weight:700}
  .dir{display:flex}
  .dir button{border-radius:0;padding:9px 16px}
  .dir button:first-child{border-radius:6px 0 0 6px}
  .dir button:last-child{border-radius:0 6px 6px 0;border-left:0}
  .dir button[aria-pressed=true][data-dir=in]{background:var(--got);color:#04150a}
  .dir button[aria-pressed=true][data-dir=out]{background:var(--paid);color:#1a0505}
  #msg{min-height:22px;color:var(--muted);margin-top:12px}
  #msg.err{color:var(--paid)}
  table{width:100%;border-collapse:collapse;font-size:14px}
  th{color:var(--muted);text-align:left;font-size:11px;letter-spacing:2px;
     text-transform:uppercase;padding:6px 8px;border-bottom:1px solid var(--rule)}
  td{padding:6px 8px;border-bottom:1px solid #171a1f;vertical-align:top}
  td.n,td.hash{color:var(--muted)}
  .kind{font-weight:700}
  .k-money{color:var(--got)}.k-count{color:var(--accent)}
  .k-task{color:var(--task)}.k-note{color:var(--note)}
  .hollow{color:var(--muted)}
  ul.plain{list-style:none;margin:0;padding:0}
  ul.plain li{padding:5px 0;border-bottom:1px solid #171a1f}
  .muted{color:var(--muted)}
  footer{margin-top:34px;color:var(--muted);font-size:13px;border-top:1px solid var(--rule);
         padding-top:10px}
</style></head><body>
<header>
  <h1><span class="b">b</span>abb-pi</h1>
  <span id="verify-badge">log …</span>
  <span id="clock"></span>
</header>

<section aria-label="Totals">
  <div class="circles">
    <div class="circle" id="c-got"><span class="num" id="got">–</span><span class="cap">GOT</span></div>
    <div class="circle" id="c-paid"><span class="num" id="paid">–</span><span class="cap">PAID</span></div>
  </div>
  <div class="row">
    <span class="owe">owe <b id="owe">–</b></span>
    <span>pending ? <b id="pending">–</b></span>
    <span>marks <b id="nmarks">–</b></span>
    <span id="counts"></span>
  </div>
</section>

<section aria-label="Record">
  <h2>Record</h2>
  <div class="forms">
    <form id="f-money">
      <label>Direction
        <span class="dir">
          <button type="button" data-dir="in" aria-pressed="true">IN</button>
          <button type="button" data-dir="out" aria-pressed="false">OUT</button>
        </span></label>
      <label>Amount<input name="amount" type="number" min="0" step="any" required></label>
      <label>Other side
        <select name="pair">
          <option value="?">? later</option><option>earned</option>
          <option>spent</option><option>cash</option><option>owe</option>
          <option>owed-me</option><option>things</option><option>mine-in</option>
        </select></label>
      <button class="primary">Stamp</button>
    </form>
    <form id="f-count">
      <label class="grow">Count what
        <input name="unit" list="units" required placeholder="boxes">
        <datalist id="units"><option>things</option><option>people</option>
          <option>pieces</option><option>boxes</option><option>loads</option>
          <option>trips</option><option>rows</option><option>heads</option>
          <option>units</option></datalist></label>
      <label>How many<input name="n" type="number" step="1" required></label>
      <button class="primary">Stamp</button>
    </form>
    <form id="f-task">
      <label class="grow">Task (planned)<input name="text" required></label>
      <button>Plan</button>
    </form>
    <form id="f-note">
      <label class="grow">Note<input name="text" required></label>
      <button>Note</button>
    </form>
  </div>
  <div id="msg" role="status"></div>
</section>

<section aria-label="Tasks and notes">
  <h2>Tasks · Notes</h2>
  <ul class="plain" id="tasks-notes"></ul>
</section>

<section aria-label="Marks">
  <h2>Marks <span class="muted">(newest first)</span></h2>
  <table><thead><tr><th>#</th><th>Kind</th><th>What</th><th>Entered</th><th>Hash</th></tr></thead>
  <tbody id="marks"></tbody></table>
</section>

<section aria-label="Devices">
  <h2>Devices</h2>
  <ul class="plain" id="devices"></ul>
  <p class="muted" id="devices-note"></p>
</section>

<footer>
  <span id="home"></span> · hash-chained JSONL · corrections cite, never edit ·
  <button id="reverify" type="button">re-verify log</button>
</footer>

<script>
const $ = id => document.getElementById(id);
const fmt = v => Number.isInteger(v) ? String(v) : v.toFixed(2);
function tick(){ $("clock").textContent =
  new Date().toLocaleTimeString([], {hour:"2-digit", minute:"2-digit"}); }
tick(); setInterval(tick, 15000);

let moneyDir = "in";
document.querySelectorAll(".dir button").forEach(b => b.onclick = () => {
  moneyDir = b.dataset.dir;
  document.querySelectorAll(".dir button").forEach(x =>
    x.setAttribute("aria-pressed", x === b));
});

function say(text, err){
  $("msg").textContent = text;
  $("msg").className = err ? "err" : "";
}
async function post(path, body){
  const r = await fetch(path, {method:"POST",
    headers:{"Content-Type":"application/json"}, body:JSON.stringify(body)});
  const j = await r.json();
  if (!r.ok) throw new Error(j.error || r.status);
  return j;
}
function wire(formId, path, build){
  $(formId).onsubmit = async e => {
    e.preventDefault();
    const f = new FormData(e.target);
    try {
      const m = await post(path, build(f));
      say("stamped #" + m.n + " · " + m.kind + " · " + m.hash);
      e.target.reset();
      if (formId === "f-money")
        document.querySelector('.dir button[data-dir="in"]').click();
      refresh();
    } catch (err) { say("can't record: " + err.message, true); }
  };
}
wire("f-money", "/api/money", f => ({dir: moneyDir,
  amount: Number(f.get("amount")), pair: f.get("pair")}));
wire("f-count", "/api/count", f => ({unit: f.get("unit"), n: Number(f.get("n"))}));
wire("f-task",  "/api/task",  f => ({text: f.get("text")}));
wire("f-note",  "/api/note",  f => ({text: f.get("text")}));
$("reverify").onclick = refresh;

function describe(m){
  const d = m.data;
  if (m.kind === "money")
    return (d.dir === "in" ? "got " : "paid ") + fmt(d.amount) +
           " · " + (d.pair || "?");
  if (m.kind === "count") return d.n + " × " + d.unit;
  return d.text || "";
}
function cell(text, cls){
  const td = document.createElement("td");
  td.textContent = text; if (cls) td.className = cls; return td;
}
async function refresh(){
  const [st, marks, dev] = await Promise.all([
    fetch("/api/status").then(r => r.json()),
    fetch("/api/marks?limit=50").then(r => r.json()),
    fetch("/api/devices").then(r => r.json())]);
  $("got").textContent = fmt(st.got);
  $("paid").textContent = fmt(st.paid);
  $("owe").textContent = fmt(st.owe);
  $("nmarks").textContent = st.marks;
  $("pending").textContent =
    marks.filter(m => m.kind === "money" && (m.data.pair || "?") === "?").length;
  $("counts").textContent = Object.entries(st.counts)
    .map(([u, n]) => u + " " + n).join(" · ");
  const badge = $("verify-badge");
  badge.textContent = st.verify ? "LOG OK" : "LOG BROKEN";
  badge.className = st.verify ? "ok" : "bad";
  $("home").textContent = st.home;

  const tn = $("tasks-notes"); tn.replaceChildren();
  marks.filter(m => m.kind === "task" || m.kind === "note").forEach(m => {
    const li = document.createElement("li");
    const k = document.createElement("span");
    k.className = "kind k-" + m.kind;
    k.textContent = (m.kind === "task" ? "○ " : "· ") + m.kind + " ";
    li.append(k, document.createTextNode(m.data.text || ""));
    tn.append(li);
  });
  if (!tn.children.length)
    tn.innerHTML = '<li class="muted">none yet</li>';

  const tb = $("marks"); tb.replaceChildren();
  [...marks].reverse().forEach(m => {
    const tr = document.createElement("tr");
    const kind = cell(m.kind, "kind k-" + m.kind);
    if (m.stratum !== "enacted") kind.classList.add("hollow");
    tr.append(cell("#" + m.n, "n"), kind, cell(describe(m)),
      cell(new Date(m.entered * 1000).toLocaleString([], {
        month:"short", day:"numeric", hour:"2-digit", minute:"2-digit"})),
      cell(m.hash, "hash"));
    tb.append(tr);
  });

  const dl = $("devices"); dl.replaceChildren();
  (dev.serial.length ? dev.serial : ["none seen"]).forEach(p => {
    const li = document.createElement("li"); li.textContent = p; dl.append(li);
  });
  $("devices-note").textContent = dev.note;
}
refresh().catch(e => say("can't reach babb-pi: " + e.message, true));
</script>
</body></html>
"""


def make_handler(root=None):
    class H(BaseHTTPRequestHandler):
        def _send(self, code, body, ct="application/json"):
            if isinstance(body, (dict, list)):
                body = json.dumps(body).encode()
            elif isinstance(body, str):
                body = body.encode()
            self.send_response(code)
            self.send_header("Content-Type", ct)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            st = Store(root)
            url = urlparse(self.path)
            if url.path == "/":
                self._send(200, HTML, "text/html; charset=utf-8")
            elif url.path == "/api/status":
                self._send(200, status(st))
            elif url.path == "/api/fold":
                self._send(200, st.fold())
            elif url.path == "/api/verify":
                self._send(200, {"ok": st.verify(), "marks": len(st.marks())})
            elif url.path == "/api/devices":
                self._send(200, devices())
            elif url.path == "/api/marks":
                try:
                    limit = int(parse_qs(url.query).get("limit", ["200"])[0])
                except ValueError:
                    return self._send(400, {"error": "limit must be an integer"})
                marks = st.marks()
                self._send(200, marks[-limit:] if limit > 0 else [])
            else:
                self._send(404, {"error": f"no such path {url.path}"})

        def do_POST(self):
            length = int(self.headers.get("Content-Length") or 0)
            if length <= 0 or length > MAX_BODY:
                return self._send(400, {"error": "body missing or too large"})
            try:
                body = json.loads(self.rfile.read(length))
            except (ValueError, UnicodeDecodeError):
                return self._send(400, {"error": "body must be JSON"})
            try:
                mark = apply_post(Store(root), urlparse(self.path).path, body)
            except Refusal as e:
                return self._send(400, {"error": str(e)})
            self._send(201, mark)

        def log_message(self, *a):
            pass

    return H


def make_server(port=8766, root=None):
    return ThreadingHTTPServer(("127.0.0.1", port), make_handler(root))


def serve(port=8766, root=None):
    print(f"babb-pi http://127.0.0.1:{port}")
    make_server(port, root).serve_forever()
