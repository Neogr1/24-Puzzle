import sys,unittest,tempfile
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"web"))
import server
from catalog import catalog,recommend
class Models(unittest.TestCase):
    def test_relative_profile(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            self.assertEqual(server.App(root/"puzzle24",root).recommended["strategy"],"warm2")
            runner=root/"puzzle24_relative"
            runner.touch()
            app=server.App(root/"puzzle24",root)
            self.assertEqual(app.recommended["strategy"],"early33")
            self.assertEqual(len(app.missing("relative")),10)
            with patch.object(app,"invoke") as invoke:
                with self.assertRaises(RuntimeError):
                    app.prepare("relative")
                self.assertEqual(invoke.call_count,10)
                self.assertEqual([call.args[0][2] for call in invoke.call_args_list[4:]],
                                 list(map(str,server.PATCHES)))
            for z in server.PATCHES:
                (root/f"patch{z}.bin").touch()
                (root/f"patch{z}.bin.zero.gz").touch()
            self.assertEqual(app.missing("relative"),app.missing("component"))
            for wrong in [{"seconds":10},{"strategy":"warm2"},{"nodes":32000000}]:
                with self.assertRaises(ValueError):
                    app.solve(dict(board=list(range(25)),profile="relative",**wrong))

    def test_catalog(self):
        rows=catalog()
        self.assertEqual(len({r["id"] for r in rows}),len(rows))
        self.assertEqual(recommend(rows)["strategy"],"warm2")
        self.assertEqual(recommend(rows)["seconds"],5)
        self.assertTrue({"packed32","dense32","reclaim20","single20","warm2","beam","ranktie","rankglobal","rankv2","cutoff4","mix3"}<={r["strategy"] for r in rows})
        for r in rows:
            server.solve_command(r["profile"],r["strategy"],r["nodes"],r["seconds"],Path("db"))
            if r["suite"]=="own_uniform100":self.assertIsNone(r["exact"])
        self.assertFalse(any(r["strategy"] in server.BEAM_STRATEGIES for r in catalog(False)))
        cutoff=next(r for r in rows if r["strategy"]=="cutoff4" and r["suite"]=="deepcubea496")
        self.assertEqual((cutoff["exact"],cutoff["cases"],cutoff["seconds"],cutoff["nodes"]),(340,496,5,0))
        mix=next(r for r in rows if r["strategy"]=="mix3" and r["suite"]=="deepcubea496")
        self.assertEqual((mix["exact"],mix["cases"],mix["seconds"],mix["nodes"]),(345,496,5,0))
    def test_exact_flags(self):
        warm=server.solve_command("component","warm2",32000000,5,Path("db"))
        for flag in ("--component-zero","--packed-records","--reserve-records","--packed-index","--packed-reclaim-single-pass","--post-weight-until","--grouped-open","--branch-stats"):self.assertIn(flag,warm)
        self.assertNotIn("--zero-direct",warm)
        self.assertEqual(warm[warm.index("--post-weight")+1],"1.4")
        self.assertEqual(warm[warm.index("--post-weight-until")+1],"2")
        self.assertNotIn("--packed-reclaim-single-pass",server.solve_command("component","reclaim20",32000000,30,Path("db")))
        self.assertEqual(server.solve_command("component","ranktie",0,5,Path("db")),["--root","db","--seconds","5","--mode","ranktie"])
        for args in [("light","warm2",32000000,5),("component","warm2",32000000,2),("zero","adaptive",32000000,5),("component","ranktie",32000000,5)]:
            with self.assertRaises(ValueError):server.solve_command(*args,Path("db"))
    def test_api_dispatch(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);native=root/"puzzle24";beam=root/"puzzle24_beam";native.touch();beam.touch()
            app=server.App(native,root,cache_seconds=0)
            board=list(range(25));board[23],board[24]=board[24],board[23]
            reply="found=1 optimal=1 lower=1 length=1 expanded=1 seconds=0.001 peak_nodes=2\nR\n"
            with patch.object(app,"missing",return_value=[]),patch.object(app,"invoke",return_value=reply) as invoke:
                for strategy in ("warm2","ranktie","rankv2","cutoff4","mix3","reclaim20","single20"):
                    n=0 if strategy in ("ranktie","rankv2","cutoff4","mix3") else 32000000
                    result=app.solve(dict(board=board,profile="component",strategy=strategy,nodes=n,seconds=5))
                    self.assertEqual(result["path"],"R")
                    self.assertEqual(invoke.call_args.args[3],str(beam.resolve()) if n==0 else None)
                app.solve({"board":board})
                self.assertIn("--post-weight",invoke.call_args.args[0])
                self.assertEqual(invoke.call_args.args[0][invoke.call_args.args[0].index("--seconds")+1],"5")
if __name__=="__main__":unittest.main()
