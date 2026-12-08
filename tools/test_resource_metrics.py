import math
import unittest
from resource_metrics import time_metrics, phase_a_metrics

class TestMetrics(unittest.TestCase):
    def test_boundaries(self):
        self.assertEqual(time_metrics([0,29,30,30.01,30.25,30.2501],30), {'over_budget_strict':3,'over_budget_250ms':1,'max_overrun_seconds':30.2501-30})
    def test_exact_budget(self):
        self.assertEqual(time_metrics([30],30)['over_budget_strict'],0)
    def test_invalid(self):
        for a,b in [([],30),([math.nan],30),([math.inf],30),([-1],30),([1],0),([1],math.nan)]:
            with self.subTest(a=a,b=b), self.assertRaises(ValueError):time_metrics(a,b)
    def setUp(self):
        self.s=dict(cases=100,solved=100,exact_rate=.99,mean_extra_moves=.02,max_extra_moves=2,max_rss_mib=2048,over_budget_250ms=0)
    def test_pass(self):self.assertTrue(phase_a_metrics(self.s,30)['phase_a_final_gate'])
    def test_budget(self):self.assertFalse(phase_a_metrics(self.s,10)['phase_a_final_gate'])
    def test_memory(self):self.assertFalse(phase_a_metrics(dict(self.s,max_rss_mib=2048.001),30)['phase_a_final_gate'])
    def test_missing_memory(self):self.assertIsNone(phase_a_metrics(dict(self.s,max_rss_mib=None),30)['memory_within_2gib']);self.assertFalse(phase_a_metrics(dict(self.s,max_rss_mib=None),30)['phase_a_final_gate'])
    def test_partial_memory(self):self.assertIsNone(phase_a_metrics(dict(self.s,rss_complete=False),30)['memory_within_2gib'])
    def test_overrun(self):self.assertFalse(phase_a_metrics(dict(self.s,over_budget_250ms=1),30)['phase_a_final_gate'])
    def test_quality(self):
        r=phase_a_metrics(dict(self.s,exact_rate=.97,mean_extra_moves=.08,max_extra_moves=4),30);self.assertTrue(r['phase_a_intermediate_gate']);self.assertFalse(r['phase_a_final_gate'])
    def test_unsolved(self):self.assertFalse(phase_a_metrics(dict(self.s,solved=99),30)['phase_a_intermediate_gate'])
    def test_unknown(self):self.assertIsNone(phase_a_metrics(dict(self.s,exact_rate=None),30)['phase_a_final_gate'])
    def test_empty(self):self.assertFalse(phase_a_metrics(dict(self.s,cases=0,solved=0),30)['phase_a_final_gate'])
if __name__=='__main__':unittest.main()
