#!/usr/bin/env python3
"""Verify neighbor probe coverage, witnesses, exclusions; export exact labels only."""
import csv,sys,json,collections
from pathlib import Path
from own_exact import move,path_states,valid,exclusions
from plan_neighbor_labels import boards
def main():
    plan,raw,features,old,new,out=map(Path,sys.argv[1:7])
    out.mkdir(parents=True,exist_ok=True)
    forbidden=exclusions(Path('benchmarks'))
    for co in (old,new):
        forbidden.update(boards(co/'labels/test.csv'))
        with (co/'cohort/manifest.csv').open(newline='') as f:forbidden.update(tuple(map(int,r['board'].split())) for r in csv.DictReader(f))
    original={}
    for split in ('train','validation'):
        rows={}
        for co in ('old','new'):
            with (features/f'{co}_{split}.csv').open(newline='') as f:
                for r in csv.DictReader(f):
                    b=tuple(int(r[f't{i}']) for i in range(25));rows[b]=(int(r['distance']),int(r['h']))
        original[split]=rows;forbidden.update(rows)
    summary={};seen=set()
    for split in ('train','validation'):
        rows=original[split];planned={}
        for l in (plan/f'{split}.txt').read_text().splitlines():
            i,d,gh,q,gq,*b=map(int,l.split());b=tuple(b)
            assert i not in planned and rows[b][0]==d and rows[move(b,gq)]==(d-1,gh)
            c=move(b,q);assert valid(c) and c not in forbidden and c not in seen
            seen.add(c);planned[i]=(d,gh,q,gq,c)
        counters=collections.Counter();labels=[];seconds=0.;finished=set();exp=0
        with (raw/f'{split}.csv').open(newline='') as f:
            for r in csv.DictReader(f):
                i=int(r['case']);d,gh,q,gq,c=planned[i]
                assert i not in finished;finished.add(i)
                assert tuple(map(int,r['board'].split()))==c and [int(r[k]) for k in ('parent_distance','good_h','move_pos','good_pos')]==[d,gh,q,gq]
                ch=int(r['child_h']);v=int(r['distance']);status=r['status'];p=r['path']
                assert 0<=ch<=d+1 and (d+1-ch)%2==0
                assert status in ('found','exhausted','timeout','different_h') and (ch!=gh)==(status=='different_h')
                if status=='found':
                    assert v==d-1 and len(p)==v
                    list(path_states(c,p))
                elif status=='exhausted':assert v==d+1 and not p
                else:assert v==-1 and not p
                if v>=0:labels.append((v,*c));assert v>=ch
                counters[status]+=1;seconds+=float(r['seconds']);exp+=int(r['expanded'])
        assert finished==planned.keys()
        with (out/f'{split}.csv').open('w',newline='') as f:
            w=csv.writer(f);w.writerow(['distance',*[f't{i}' for i in range(25)]]);w.writerows(labels)
        summary[split]=dict(probes=len(planned),counts=dict(counters),exact=len(labels),new_negative_pairs=counters['exhausted'],seconds=seconds,expanded=exp)
    (out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
