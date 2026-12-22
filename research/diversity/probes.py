"""Collect fixed-width trials on preselected misses. No equal-budget inference."""
from pathlib import Path
import sys,csv,collections
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'full'))
from analyze import ROOT,DIR,readpublic,dump,replay
OUT=DIR.parent/'relative_diversity'
public=readpublic(ROOT/'benchmarks/deepcubea496.txt')
inputs=readpublic(OUT/'localmiss.in',21)
remote={int(r['case']):r for r in csv.DictReader(open(DIR/'learned_10.csv'))}
common={i for i,r in remote.items() if r['opt']!=r['length']} & set(inputs)
def read(paths):
    got=collections.defaultdict(dict)
    won=collections.defaultdict(list)
    for p in paths:
        for r in csv.DictReader(open(p)):
            i=int(r['case'])
            upper,b=inputs[i]
            assert int(r['upper'])==upper
            opt,orig=public[i]
            assert b==orig
            key=tuple(int(r[k]) for k in ('first','period','variant','width'))
            assert key not in got[i]
            got[i][key]=r
            if r['path']:
                assert opt<=len(r['path'])<upper
                replay(b,r['path'])
                won[key].append(i)
    print('boards',len(got),'trials',sum(map(len,got.values())))
    print('coverage',sorted({i for v in won.values() for i in v}),'persistent',sorted({i for v in won.values() for i in v}&common))
    for k,v in sorted(won.items(),key=lambda p:-len(p[1])):
        print(k,len(v),sorted(set(v)&common),sorted(set(v)-common))
    return got
if __name__=='__main__':
    args=sys.argv[1:]
    advanced=args[:1]==['--advanced']
    if advanced:args=args[1:]
    dest=OUT/('advanced.csv' if advanced else 'probe.csv')
    got=read(args or [dest])
    expected=24 if advanced else 39
    assert set(got)==set(inputs) and all(len(d)==expected and set(d)==set(next(iter(got.values()))) for d in got.values())
    if args:dump([got[i][key] for i in sorted(got) for key in sorted(got[i])],dest)
