#!/usr/bin/env python3
"""Frozen independent quality-first evaluation; never training data."""
import argparse,csv,random,hashlib,json
from pathlib import Path
from own_exact import exclusions,valid

def generate(out,excluded):
    rng=random.Random(0x24D1209); used=set(excluded); out.mkdir(parents=True,exist_ok=True)
    summary={}
    for name,threshold in [('uniform40',0),('high_md40',86)]:
        rows=[]; attempts=0
        while len(rows)<40:
            a=list(range(25));rng.shuffle(a);attempts+=1
            if not valid(tuple(a)):
                i,j=a.index(0),a.index(1);a[i],a[j]=a[j],a[i]
            b=tuple(a)
            assert valid(b)
            md=sum(abs(i//5-t//5)+abs(i%5-t%5) for i,t in enumerate(b) if t!=24)
            if md<threshold or b in used:continue
            used.add(b);rows.append((b,md))
        f=out/(name+'.txt')
        f.write_text(''.join(f'{i} -1 '+ ' '.join(map(str,b))+'\n' for i,(b,md) in enumerate(rows)))
        summary[name]={'n':len(rows),'attempts':attempts,'md_min':min(x[1] for x in rows),'md_max':max(x[1] for x in rows),'md_mean':sum(x[1] for x in rows)/len(rows),'sha256':hashlib.sha256(f.read_bytes()).hexdigest()}
    (out/'manifest.json').write_text(json.dumps(summary,indent=2)+'\n')
    return summary

def main():
    p=argparse.ArgumentParser();p.add_argument('--out',type=Path,required=True);p.add_argument('--exact',type=Path,required=True);p.add_argument('--hard',type=Path,required=True);p.add_argument('--previous',type=Path,required=True);p.add_argument('--wide',type=Path,required=True);p.add_argument('--root',type=Path,default=Path('benchmarks'));a=p.parse_args()
    ex=exclusions(a.root)
    for cohort in (a.exact,a.hard):
        for split in ('train','validation','test'):
            with (cohort/'labels'/f'{split}.csv').open() as f:
                for r in csv.DictReader(f):ex.add(tuple(int(r[f't{i}']) for i in range(25)))
        with (cohort/'cohort'/'manifest.csv').open() as f:
            for r in csv.DictReader(f):ex.add(tuple(map(int,r['board'].split())))
    for name in ('uniform40','high_md40'):
        matches=list(a.previous.rglob(name+'.txt'))
        if len(matches)!=1:raise ValueError('previous cohort missing or ambiguous')
        rows=[tuple(map(int,l.split()[2:])) for l in matches[0].read_text().splitlines() if l.strip() and not l.startswith('#')]
        if len(rows)!=40 or any(len(b)!=25 or not valid(b) for b in rows):raise ValueError('previous cohort malformed')
        ex.update(rows)
    old=set()
    for path in a.wide.glob('30s/stress30/baseline_*.csv'):
        with path.open() as f:
            old.update(tuple(map(int,r['board'].split())) for r in csv.DictReader(f))
    if len(old)!=30:raise ValueError('prior stress cohort missing')
    ex.update(old)
    print(json.dumps(generate(a.out,ex),indent=2))
if __name__=='__main__':main()
