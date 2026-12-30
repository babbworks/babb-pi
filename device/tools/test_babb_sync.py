#!/usr/bin/env python3
"""Host tests for babb-sync: fake serial, golden C-journal export."""
import datetime, importlib.util, json, os, sys, tempfile, unittest

from importlib.machinery import SourceFileLoader
spec = importlib.util.spec_from_loader(
    "babb_sync", SourceFileLoader(
        "babb_sync", os.path.join(os.path.dirname(__file__), "babb-sync")))
bs = importlib.util.module_from_spec(spec); spec.loader.exec_module(bs)

# Golden export produced by the C journal (core+journal, boot 42):
# WORK begin, ANCHOR wall=29976387 tz=-300, WORK end. Chain values
# are C-computed CRCs; Python reconstruction must reproduce them.
GOLDEN = """\
{"seq":1,"occ":1000,"commit":1010,"boot":42,"inst":1,"inst2":0,"cite":0,"cls":0,"phase":0,"stratum":0,"sanc":0,"prov":0,"assoc":"","wall":0,"tz":0,"chain":1301166073}
{"seq":2,"occ":2000,"commit":2010,"boot":42,"inst":0,"inst2":0,"cite":0,"cls":0,"phase":7,"stratum":0,"sanc":0,"prov":1047,"assoc":"","wall":29976387,"tz":-300,"chain":419996914}
{"seq":3,"occ":61000,"commit":61010,"boot":42,"inst":1,"inst2":0,"cite":0,"cls":0,"phase":1,"stratum":0,"sanc":0,"prov":0,"assoc":"","wall":0,"tz":0,"chain":2359166053}
"""

class FakeSerial:
    """Scripted device: replies queued per command prefix."""
    def __init__(self, replies):
        self.replies = replies; self.sent = []; self.queue = []
    def write_line(self, line):
        self.sent.append(line)
        for prefix, lines in self.replies.items():
            if line.startswith(prefix):
                self.queue += list(lines); return
        raise AssertionError(f"unexpected command {line!r}")
    def read_line(self, timeout=None):
        if not self.queue:
            raise TimeoutError("fake device silent")
        return self.queue.pop(0)
    def close(self): pass

class TestChain(unittest.TestCase):
    def marks(self):
        return [json.loads(l) for l in GOLDEN.splitlines()]
    def test_golden_chain_verifies(self):
        verified, gaps, err = bs.verify_chain(self.marks())
        self.assertEqual((verified, gaps, err), (3, [], None))
    def test_tamper_detected(self):
        m = self.marks(); m[1]["wall"] += 1
        verified, _, err = bs.verify_chain(m)
        self.assertEqual(verified, 1)
        self.assertIn("seq 2", err)
    def test_gap_reported_not_assumed(self):
        m = self.marks(); del m[1]
        verified, gaps, err = bs.verify_chain(m)
        self.assertEqual(verified, 1)
        self.assertEqual(gaps, [(2, 2)])
        self.assertIn("unverifiable", err)

class TestProtocol(unittest.TestCase):
    def test_anchor_sends_epoch_and_tz(self):
        dev = FakeSerial({"ANCHOR": ["ANCHOR-OK seq=4 wall=29976387 tz=-300"]})
        now = datetime.datetime(2026, 12, 29, 17, 27,
            tzinfo=datetime.timezone(datetime.timedelta(hours=-5)))
        bs.cmd_anchor(dev, now=now)
        self.assertEqual(dev.sent, ["ANCHOR 29976387 -300"])
    def test_anchor_refusal_loud(self):
        dev = FakeSerial({"ANCHOR": ["ANCHOR-FAIL seq=0"]})
        with self.assertRaises(SystemExit):
            bs.cmd_anchor(dev)
    def test_status_parses(self):
        dev = FakeSerial({"STATUS": [
            "JOURNAL ok=1 marks=3 stubs=3 gaps=0 torn=0 append=324 "
            "free=1000 cap_marks=9 core_marks=3 next_seq=4 overflow=0",
            "ANCHOR wall=29976387 tz=-300 boot=42"]})
        fields, anchor = bs.cmd_status(dev)
        self.assertEqual(fields["marks"], "3")
        self.assertEqual(anchor["wall"], "29976387")
    def test_export_byte_count_checked(self):
        payload = GOLDEN
        dev = FakeSerial({"EXPORT": payload.splitlines() +
                          [f"EXPORT-END bytes={len(payload.encode())}"]})
        self.assertEqual(bs.cmd_export(dev), payload)
        dev = FakeSerial({"EXPORT": payload.splitlines() +
                          ["EXPORT-END bytes=1"]})
        with self.assertRaises(SystemExit):
            bs.cmd_export(dev)
    def test_export_end_to_end_archives(self):
        payload = GOLDEN
        dev = FakeSerial({"EXPORT": payload.splitlines() +
                          [f"EXPORT-END bytes={len(payload.encode())}"]})
        with tempfile.TemporaryDirectory() as d:
            rc = bs.main(["export", "--out", d], transport=dev)
            self.assertEqual(rc, 0)
            files = sorted(os.listdir(d))
            self.assertEqual(len(files), 2)
            self.assertTrue(files[0].endswith(".jsonl"))
            self.assertTrue(files[1].endswith(".jsonl.sha256"))
            with open(os.path.join(d, files[0])) as f:
                self.assertEqual(f.read(), payload)

if __name__ == "__main__":
    unittest.main(verbosity=2)
