#!/usr/bin/env python3
"""Freeze disjoint train/validation neighbor probes. Test boards are exclusion keys only."""
import csv,json,random,hashlib,collections,sys
from pathlib import Path
from own_exact import GOAL,ADJ,move,valid,exclusions
def boards(path):
    with path.open(newline='') as f:
        return {tuple(int(r[f't{i}']) for i in range(25)) for r in csv.DictReader(f)}
def main():
    features,old,new,out=map(Path,sys.argv[1:5])
    out.mkdir(parents=True,exist_ok=True)
    data={}
    excluded=exclusions(Path('benchmarks'))
    for root in (old,new):
        with (root/'cohort/manifest.csv').open(newline='') as f:
            excluded.update(tuple(map(int,r['board'].split())) for r in csv.DictReader(f))
        excluded.update(boards(root/'labels/test.csv'))
    for split in ('train','validation'):
        rows={}
        for cohort in ('old','new'):
            with (features/f'{cohort}_{split}.csv').open(newline='') as f:
                for r in csv.DictReader(f):
                    b=tuple(int(r[f't{i}']) for i in range(25));d=int(r['distance']);h=int(r['h'])
                    if b in rows or not valid(b) or not 0<=h<=d or (d-h)%2:raise ValueError('feature input')
                    rows[b]=(d,h)
        data[split]=rows
    if len(data['train'])!=6420 or len(data['validation'])!=1923 or data['train'].keys()&data['validation'].keys():raise ValueError('split count/overlap')
    excluded.update(data['train']);excluded.update(data['validation'])
    # Build candidates for all anchors before sampling; discard any cross-split child.
    pool={}
    for split,rows in data.items():
        probes={}
        for b,(d,h) in rows.items():
            if d<40:continue
            z=b.index(24);good=[(rows[c][1],q,c) for q in ADJ[z] if (c:=move(b,q)) in rows and rows[c][0]==d-1]
            if not good:continue
            gh,gq,g=min(good)
            for q in ADJ[z]:
                c=move(b,q)
                if c in excluded:continue
                key=(b,q)
                probes[key]=(c,d,gh,gq,g)
        pool[split]=probes
    overlap={v[0] for v in pool['train'].values()}&{v[0] for v in pool['validation'].values()}
    rng=random.Random(0x24beef)
    summary={}
    for split,limit in [('train',600),('validation',250)]:
        probes=pool[split];items=sorted((k,v) for k,v in probes.items() if v[0] not in overlap)
        # One probe per novel child; sample harder strata first, shuffle within each stratum.
        rng.shuffle(items);items.sort(key=lambda kv:-(kv[1][1]//20))
        selected=[];seen=set()
        for (b,q),(c,d,gh,gq,g) in items:
            if c in seen:continue
            seen.add(c);selected.append((b,q,c,d,gh,gq,g))
            if len(selected)>=limit:break
        p=out/f'{split}.txt'
        with p.open('w') as f:
            for i,(b,q,c,d,gh,gq,g) in enumerate(selected):
                f.write(f'{i} {d} {gh} {q} {gq} '+' '.join(map(str,b))+'\n')
        summary[split]=dict(pool=len(probes),selected=len(selected),depth_hist=dict(collections.Counter(d//20*20 for b,q,c,d,gh,gq,g in selected)),sha256=hashlib.sha256(p.read_bytes()).hexdigest())
    summary['cross_split_children_excluded']=len(overlap)
    (out/'manifest.json').write_text(json.dumps(summary,indent=2)+'\n')
    print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
