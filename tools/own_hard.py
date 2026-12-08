#!/usr/bin/env python3
"""Predeclared hard roots; exclude all previous roots and exported labels."""
import argparse,csv,hashlib,json,random
from pathlib import Path
from collections import Counter
from own_exact import GOAL,ADJ,SPLITS,valid,move,exclusions,extract

ROOT_HASH='a174cbc88ba2af0dec6f18ccb6c171b7b8b4089f50e814f6aee4590f7820c09a'
def prior_states(prior):
    old=set()
    with (prior/'cohort/manifest.csv').open(newline='') as f:
        rows=list(csv.DictReader(f))
    if len(rows)!=144:raise ValueError('prior root count')
    old.update(tuple(map(int,r['board'].split())) for r in rows)
    for split,n in zip(SPLITS,(3064,964,895)):
        with (prior/'labels'/f'{split}.csv').open(newline='') as f:
            rows=list(csv.DictReader(f))
        if len(rows)!=n:raise ValueError('prior label count')
        old.update(tuple(int(r[f't{i}']) for i in range(25)) for r in rows)
    return old

def generate(root,out,prior):
    used=exclusions(root)|prior_states(prior)
    if len(used)!=5607:raise ValueError('frozen exclusions changed')
    rng=random.Random(0x24eac8);rows=[]
    for name,steps in [('walk160',160),('walk240',240),('uniform',-1)]:
        for i in range(40):
            while True:
                b=GOAL;prev=-1
                if steps<0:
                    a=list(b);rng.shuffle(a)
                    if not valid(a):x,y=a.index(0),a.index(1);a[x],a[y]=a[y],a[x]
                    b=tuple(a)
                else:
                    for _ in range(steps):
                        z=b.index(24);q=rng.choice([x for x in ADJ[z] if x!=prev]);b=move(b,q);prev=z
                if b not in used:break
            assert valid(b);used.add(b)
            split='train' if i%5<3 else 'validation' if i%5==3 else 'test'
            rows.append((len(rows)+1,name,split,b))
    out.mkdir(parents=True,exist_ok=True)
    p=out/'own_hard_roots.txt'
    p.write_text('# Hard independent roots; seed 0x24eac8; unknown optimum\n'+''.join(f'{i} -1 '+' '.join(map(str,b))+'\n' for i,_,_,b in rows))
    if hashlib.sha256(p.read_bytes()).hexdigest()!=ROOT_HASH:raise ValueError('frozen root hash mismatch')
    with (out/'manifest.csv').open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['case','stratum','split','board']);w.writerows((i,s,t,' '.join(map(str,b))) for i,s,t,b in rows)
    print('roots=120',ROOT_HASH,dict(Counter(t for _,_,t,_ in rows)))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('mode',choices=['generate','extract']);p.add_argument('--root',type=Path,default=Path('benchmarks'));p.add_argument('--prior',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--manifest',type=Path);p.add_argument('--raw',type=Path);a=p.parse_args()
    if a.mode=='generate':generate(a.root,a.out,a.prior)
    else:
        extract(a.root,a.out,a.manifest,a.raw,prior_states(a.prior))
        report={}
        for split in SPLITS:
            with (a.out/f'{split}.csv').open(newline='') as f:
                d=[int(r['distance']) for r in csv.DictReader(f)]
            report[split]={'total':len(d),'ge60':sum(x>=60 for x in d),'ge80':sum(x>=80 for x in d),'ge100':sum(x>=100 for x in d),'max':max(d,default=None)}
        (a.out/'hard_distance_histogram.json').write_text(json.dumps(report,indent=2)+'\n')
        print(json.dumps(report,indent=2))
if __name__=='__main__':main()
