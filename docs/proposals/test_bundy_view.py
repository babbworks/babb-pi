import unittest

from stream_kernel.kernel import Act, Phase
from bundy_view import project


def event(phase, key, kind, tick, boot="boot-1"):
    return Act("begin" if phase == Phase.BEGIN else "end", "babb", "personal",
               verb="OPEN", phase=phase, roles={"s": "babb", "o": "personal", "k": kind},
               data={"session": "session-1", "key": key, "tick": tick, "boot": boot})


class BundyViewTests(unittest.TestCase):
    def test_totals_and_paused_gap(self):
        rows = [event(Phase.BEGIN, "a", "work", 0), event(Phase.END, "a", "work", 25),
                event(Phase.BEGIN, "b", "related", 25), event(Phase.END, "b", "related", 30),
                event(Phase.BEGIN, "c", "break", 30), event(Phase.END, "c", "break", 40),
                event(Phase.BEGIN, "d", "work", 50), event(Phase.END, "d", "work", 55)]
        result = project(rows, "session-1")
        self.assertEqual(result["totals"], {"work": 30, "related": 5, "break": 10})
        self.assertEqual(result["work_total"], 35)
        self.assertEqual(result["anomalies"], [])

    def test_mismatch_and_interrupted_clock_are_not_counted(self):
        rows = [event(Phase.BEGIN, "a", "work", 0), event(Phase.END, "a", "break", 10),
                event(Phase.BEGIN, "b", "work", 11), event(Phase.END, "b", "work", 20, "boot-2"),
                event(Phase.BEGIN, "c", "related", 21)]
        result = project(rows, "session-1")
        self.assertEqual(result["work_total"], 0)
        self.assertEqual([a[0] for a in result["anomalies"]], ["kind-mismatch", "incomparable-clock"])
        self.assertEqual(len(result["open"]), 1)

    def test_ambiguous_duplicate_is_excluded(self):
        rows = [event(Phase.BEGIN, "a", "work", 0),
                event(Phase.BEGIN, "a", "work", 1),
                event(Phase.END, "a", "work", 10)]
        result = project(rows, "session-1")
        self.assertEqual(result["work_total"], 0)
        self.assertEqual([a[0] for a in result["anomalies"]],
                         ["duplicate-begin", "ambiguous-end"])


if __name__ == "__main__":
    unittest.main()
