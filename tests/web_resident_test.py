import sys, tempfile, time, unittest
from pathlib import Path
import subprocess
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"web"))
from resident import ResidentSolver

class ResidentTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        root=Path(self.temp.name)
        self.fake=root/"native"
        self.fake.write_text("""#!/usr/bin/env python3
import sys,time
print("P24_READY",flush=True)
n=0
for line in sys.stdin:
    if '"hang"' in line:time.sleep(10)
    if '"error"' in line:
        print("error: fake failure",flush=True);print("P24_END\\t1",flush=True);break
    n+=1
    print("P24_PROGRESS\\tloading\\t"+("cache_hit" if n>1 else "cache_miss")+"\\t",flush=True)
    print("found=1 optimal=1 lower=0 length=0 expanded=0 seconds=0 peak_nodes=0",flush=True)
    print("",flush=True)
    print("P24_END\\t0",flush=True)
""")
        self.fake.chmod(0o755)
        self.events=[]
        self.worker=ResidentSolver(str(self.fake),root,1,self.events.append)
        self.board=" ".join(map(str,range(25)))
    def tearDown(self):
        self.worker.close();self.temp.cleanup()
    def run_worker(self,args=("solve",),profile="component"):
        return self.worker.run(list(args),self.board,profile,3)
    def test_reuse_and_switch(self):
        self.assertTrue(self.run_worker().endswith("\n\n"))
        p=self.worker.proc
        self.assertIn("cache_miss",self.events[-1])
        self.run_worker(("beam",))
        self.assertIs(self.worker.proc,p)
        self.assertIn("cache_hit",self.events[-1])
        self.assertEqual(self.worker.snapshot()["state"],"idle")
        self.run_worker(profile="zero")
        self.assertIsNot(self.worker.proc,p)
        self.assertIsNotNone(p.poll())
        self.assertIn("cache_miss",self.events[-1])
    def test_expiry_and_release(self):
        self.run_worker();p=self.worker.proc
        end=time.monotonic()+3
        while self.worker.snapshot()["state"]!="empty" and time.monotonic()<end:time.sleep(.03)
        self.assertEqual(self.worker.snapshot()["state"],"empty")
        # Expiry runs under the worker lock; close synchronizes with cleanup.
        self.worker.close();self.assertIsNotNone(p.poll())
        self.run_worker();self.worker.close();self.assertEqual(self.worker.snapshot()["state"],"empty")
    def test_error_recovery(self):
        with self.assertRaisesRegex(RuntimeError,"fake failure"):self.run_worker(("error",))
        self.assertEqual(self.worker.snapshot()["state"],"empty")
        self.assertIn("found=1",self.run_worker())
    def test_timeout_recovery(self):
        with self.assertRaises(subprocess.TimeoutExpired):self.worker.run(["hang"],self.board,"component",.1)
        self.assertEqual(self.worker.snapshot()["state"],"empty")
        self.assertIn("found=1",self.run_worker())
if __name__=="__main__":unittest.main()
