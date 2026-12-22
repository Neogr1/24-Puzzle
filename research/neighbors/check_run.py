"""Replay all stored solutions. Optionally import run CSV and local 10s data."""
from boards import boards,ROOT
from analyze import dump,load
import argparse,importlib.util
from pathlib import Path
path=ROOT/'research/diversity/report.py'
spec=importlib.util.spec_from_file_location('compare_arms',path)
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
report=module.report
out=ROOT/'benchmarks/relative_diversity'
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--import-run',type=Path)
    parser.add_argument('--import-ten',nargs='+',type=Path)
    parser.add_argument('--only-ten',action='store_true')
    parser.add_argument('--only-run',action='store_true')
    args=parser.parse_args()
    cases={i:(k,b) for i,k,*b in boards()}
    assert len(cases)==800
    if not args.only_run:
        ten=out/'ten.csv'
        inputs={i:cases[i] for i in range(1,497)}
        d=load(args.import_ten or [ten],inputs,[20])
        if args.import_ten:dump([p[20] for p in d.values()],ten)
        report('public',d,[20],10)
        miss=[i for i,p in d.items() if p[20]['length']!=p[20]['opt']]
        print('  missed',miss)
        print('  distance>=98',sum(1 for i,p in d.items() if inputs[i][0]>=98 and i not in miss))
    if args.only_ten:return
    arms=[9,17,18,19]
    paths=[out/('edge_%d.csv'%m) for m in arms]
    d=load([args.import_run/'edges.csv'] if args.import_run else paths,cases,arms)
    if args.import_run:
        for m,p in zip(arms,paths):dump([v[m] for v in d.values()],p)
    screen={int(s.split()[0]) for s in (ROOT/'benchmarks/relative_full/screen.in').read_text().splitlines()}
    for name,lo,hi in [('public',1,496),('Korf',1001,1050),('fresh94',4001,4094),('new160',5001,5160)]:
        sub={i:d[i] for i in range(lo,hi+1)}
        report(name,sub,arms,5)
        if lo in (1,1001):
            other=[p for i,p in sub.items() if i not in screen]
            print('  outside screen',len(other),[sum(p[m]['opt']==p[m]['length'] for p in other) for m in arms])
    report('unlabeled254',{i:p for i,p in d.items() if i>4000},arms,5)
if __name__=='__main__':main()
