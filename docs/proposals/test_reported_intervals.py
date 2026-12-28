"""Focused probes for the isolated reported-interval experiment."""
import unittest

from stream_kernel.kernel import Act, Kernel, Phase, Stratum
from test_kernel import opening


def record(phase, key, *, verb="START", sequence=0):
    return Act("act", "root", "plant", verb=verb, phase=phase,
               stratum=Stratum.REPORTED,
               roles={"s": "root", "o": "plant", "src": "root",
                      "m": {"type": "void"}},
               data={"key": key, "sequence": sequence})


class ReportedIntervalTests(unittest.TestCase):
    def setUp(self):
        self.kernel = Kernel()
        self.assertTrue(self.kernel.apply(Act("genesis", "root", "plant", data=opening())).accepted)

    def test_begin_end_and_no_enacted_effect(self):
        before = self.kernel.effect_digest()
        self.assertTrue(self.kernel.apply(record(Phase.BEGIN, "one")).accepted)
        self.assertTrue(self.kernel.apply(record(Phase.END, "one")).accepted)
        self.assertEqual(self.kernel.effect_digest(), before)
        self.assertEqual(self.kernel.boards["plant"].intervals, {})

    def test_orphan_and_second_begin_refused(self):
        self.assertEqual(self.kernel.apply(record(Phase.END, "missing")).code, 603)
        self.assertTrue(self.kernel.apply(record(Phase.BEGIN, "one", sequence=1)).accepted)
        self.assertEqual(self.kernel.apply(record(Phase.BEGIN, "one", sequence=2)).code, 706)

    def test_different_coordinate_does_not_close_interval(self):
        self.assertTrue(self.kernel.apply(record(Phase.BEGIN, "one")).accepted)
        self.assertEqual(self.kernel.apply(record(Phase.END, "one", verb="FINISH")).code, 603)
        self.assertTrue(self.kernel.apply(record(Phase.END, "one")).accepted)

    def test_distinct_intervals_can_be_open(self):
        self.assertTrue(self.kernel.apply(record(Phase.BEGIN, "one")).accepted)
        self.assertTrue(self.kernel.apply(record(Phase.BEGIN, "two")).accepted)
        self.assertTrue(self.kernel.apply(record(Phase.END, "one")).accepted)
        self.assertTrue(self.kernel.apply(record(Phase.END, "two")).accepted)


if __name__ == "__main__":
    unittest.main()
