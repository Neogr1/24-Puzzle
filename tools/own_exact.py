#!/usr/bin/env python3
"""Fixed independent label cohort and leakage-safe exact suffix extraction."""
import argparse, csv, hashlib, json, random, re
from collections import Counter, defaultdict
from pathlib import Path

GOAL=tuple(range(25)); ADJ=tuple(tuple(q for q in range(25) if abs(p//5-q//5)+abs(p%5-q%5)==1) for p in range(25))
SPLITS=('train','validation','test')

def move(b,p):
    z=b.index(24)
    if p not in ADJ[z]: raise ValueError('illegal move')
    b=list(b); b[z],b[p]=b[p],b[z]; return tuple(b)

def path_states(b,path):
    yield b
    for m in path:
        z=b.index(24); b=move(b,z+{'L':-1,'R':1,'U':-5,'D':5}[m]); yield b
    if b!=GOAL: raise ValueError('path does not solve board')

def valid(b):
    return sorted(b)==list(GOAL) and sum(a>c for i,a in enumerate(b) if a!=24 for c in b[i+1:] if c!=24)%2==0

def exclusions(root):
    out={GOAL}
    for name in ('korf50.txt','deepcubea496.txt','own_uniform100.txt'):
        for l in (root/name).read_text().splitlines():
            if l.strip() and not l.startswith('#'):out.add(tuple(map(int,l.split()[2:])))
    return out

def generate(root,out):
    rng=random.Random(0x24eac7); used=exclusions(root); rows=[]
    for name,steps,n in [('walk40',40,40),('walk80',80,40),('walk160',160,40),('uniform',-1,24)]:
        for i in range(n):
            while True:
                b=GOAL; prev=-1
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
    (out/'own_exact_roots.txt').write_text('# Predeclared roots, unknown optimum; seed 0x24eac7\n'+''.join(f'{i} -1 '+ ' '.join(map(str,b))+'\n' for i,_,_,b in rows))
    with (out/'manifest.csv').open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['case','stratum','split','board']);w.writerows((i,s,t,' '.join(map(str,b))) for i,s,t,b in rows)
    print('cohort',len(rows),'sha256',hashlib.sha256((out/'own_exact_roots.txt').read_bytes()).hexdigest())

def extract(root,out,manifest,raw,extra_excluded=()):
    with manifest.open(newline='') as f: cases={int(r['case']):r for r in csv.DictReader(f)}
    if not cases:raise ValueError('empty manifest')
    results={}; excluded=exclusions(root)|set(extra_excluded); owners=defaultdict(set); labels={}; stats=defaultdict(Counter)
    for file in sorted(raw.glob('*.csv')):
        if not re.fullmatch(r'label_\d+\.csv',file.name):continue
        with file.open(newline='') as f:
            for r in csv.DictReader(f):
                i=int(r['case']); c=cases[i]; b=tuple(map(int,r['board'].split()))
                if i in results or c['board']!=r['board'] or not valid(b) or int(r['known_optimal'])!=-1:raise ValueError('invalid or duplicate root')
                found=r['found']=='1'; exact=r['optimal']=='1'; length=int(r['length']); lower=int(r['lower']); s=stats[(c['stratum'],c['split'])];s['roots']+=1
                if lower<0 or (found and (lower>length or length!=len(r['path']))) or (not found and (exact or length!=-1 or r['path'])):raise ValueError('invalid bounds')
                states=list(path_states(b,r['path'])) if found else []
                if found:s['solved']+=1
                if exact:
                    if not found or lower!=length:raise ValueError('invalid certificate')
                    s['certified']+=1
                    for j,state in enumerate(states):
                        d=length-j
                        if state in labels and labels[state]!=d:raise ValueError('contradictory exact labels')
                        labels[state]=d;owners[state].add(c['split'])
                results[i]={'case':i,'stratum':c['stratum'],'split':c['split'],'found':int(found),'certified':int(exact),'lower':lower,'length':length,'seconds':float(r['seconds'])}
    if set(results)!=set(cases):raise ValueError('missing roots')
    # Holdout roots are never training suffixes, even when not certified.
    root_owners=defaultdict(set)
    for c in cases.values():root_owners[tuple(map(int,c['board'].split()))].add(c['split'])
    out.mkdir(parents=True,exist_ok=True);counts={}
    for split in SPLITS:
        selected=sorted((labels[b],b) for b,groups in owners.items() if groups=={split} and b not in excluded and (not root_owners[b] or root_owners[b]=={split}))
        counts[split]=len(selected)
        with (out/f'{split}.csv').open('w',newline='') as f:
            w=csv.writer(f);w.writerow(['distance',*['t'+str(i) for i in range(25)]]);w.writerows((d,*b) for d,b in selected)
    with (out/'root_results.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(next(iter(results.values()))));w.writeheader();w.writerows(results[i] for i in sorted(results))
    summary={'roots':len(cases),'certified':sum(r['certified'] for r in results.values()),'labels':counts,'cross_split_states_dropped':sum(len(v)>1 for v in owners.values()),'strata':{'/'.join(k):dict(v) for k,v in sorted(stats.items())}}
    (out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))

def main():
    p=argparse.ArgumentParser();p.add_argument('mode',choices=['generate','extract']);p.add_argument('--root',type=Path,default=Path('benchmarks'));p.add_argument('--out',type=Path,required=True);p.add_argument('--manifest',type=Path);p.add_argument('--raw',type=Path);a=p.parse_args()
    if a.mode=='generate':generate(a.root,a.out)
    else:extract(a.root,a.out,a.manifest,a.raw)
if __name__=='__main__':main()
