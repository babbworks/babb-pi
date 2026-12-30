import json, sys, tempfile, threading, urllib.request, urllib.error
sys.path.insert(0, "/home/hatch/workspace/babb-pi-app")
from babb_pi.server import make_server


def req(base, path, body=None):
    data = json.dumps(body).encode() if body is not None else None
    r = urllib.request.Request(base + path, data=data,
                               headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(r) as resp:
            return resp.status, resp.read().decode()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode()


def test_browser_ui_and_api():
    with tempfile.TemporaryDirectory() as d:
        srv = make_server(0, root=d)
        base = f"http://127.0.0.1:{srv.server_address[1]}"
        t = threading.Thread(target=srv.serve_forever, daemon=True)
        t.start()
        try:
            code, html = req(base, "/")
            assert code == 200 and "babb-pi" in html
            for form in ("f-money", "f-count", "f-task", "f-note"):
                assert form in html
            assert "GOT" in html and "PAID" in html

            code, body = req(base, "/api/money",
                             {"dir": "in", "amount": 120, "pair": "earned"})
            assert code == 201 and json.loads(body)["n"] == 1
            code, _ = req(base, "/api/money",
                          {"dir": "out", "amount": 45, "pair": "?"})
            assert code == 201
            code, _ = req(base, "/api/count", {"unit": "boxes", "n": 17})
            assert code == 201
            code, body = req(base, "/api/task", {"text": "call supplier"})
            assert code == 201 and json.loads(body)["stratum"] == "planned"
            code, _ = req(base, "/api/note", {"text": "gate code changed"})
            assert code == 201

            code, body = req(base, "/api/fold")
            f = json.loads(body)
            assert f["got"] == 120 and f["paid"] == 45
            assert f["counts"]["boxes"] == 17 and f["marks"] == 5

            code, body = req(base, "/api/status")
            st = json.loads(body)
            assert st["verify"] is True and st["home"] == d

            code, body = req(base, "/api/verify")
            assert json.loads(body) == {"ok": True, "marks": 5}

            code, body = req(base, "/api/marks?limit=2")
            assert [m["n"] for m in json.loads(body)] == [4, 5]

            code, body = req(base, "/api/devices")
            assert "serial" in json.loads(body)

            # refusals are loud and write nothing
            for path, bad in [
                ("/api/money", {"dir": "sideways", "amount": 5}),
                ("/api/money", {"dir": "in", "amount": -5}),
                ("/api/money", {"dir": "in", "amount": 5, "pair": "bogus"}),
                ("/api/count", {"unit": "boxes", "n": 0}),
                ("/api/count", {"unit": "", "n": 3}),
                ("/api/task", {"text": "  "}),
                ("/api/note", {}),
                ("/api/nope", {}),
            ]:
                code, body = req(base, path, bad)
                assert code == 400 and "error" in json.loads(body), (path, bad)
            code, body = req(base, "/api/fold")
            assert json.loads(body)["marks"] == 5

            code, _ = req(base, "/api/nope")
            assert code == 404
        finally:
            srv.shutdown()
            srv.server_close()
