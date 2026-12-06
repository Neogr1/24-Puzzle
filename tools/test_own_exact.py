#!/usr/bin/env python3
"""Small deterministic cohort and exact-path overlap fixture."""
import tempfile,csv,pathlib,json
import own_exact as m
with tempfile.TemporaryDirectory() as t:
    r=pathlib.Path(t)
    for n in ('korf50.txt','deepcubea496.txt','own_uniform100.txt'):(r/n).write_text('')
    m.generate(r,r/'cohort');m.generate(r,r/'cohort2')
    assert (r/'cohort/manifest.csv').read_bytes()==(r/'cohort2/manifest.csv').read_bytes()
    raw=r/'raw';raw.mkdir();b1=m.move(m.GOAL,23);b2=m.move(b1,22);b3=m.move(m.GOAL,19)
    rows=[(1,'train',b2,'RR'),(2,'test',b1,'R'),(3,'validation',b3,'D')]
    with (r/'manifest.csv').open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['case','stratum','split','board']);w.writerows((i,'fixture',s,' '.join(map(str,b))) for i,s,b,p in rows)
    with (raw/'label_0.csv').open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['case','board','known_optimal','found','optimal','length','lower','path','seconds']);w.writerows((i,' '.join(map(str,b)),-1,1,1,len(p),len(p),p,0.01) for i,s,b,p in rows)
    m.extract(r,r/'result',r/'manifest.csv',raw)
    s=json.loads((r/'result/summary.json').read_text())
    assert s['certified']==3 and s['labels']=={'train':1,'validation':1,'test':0}
    assert s['cross_split_states_dropped']==2
    print('PASS deterministic cohort and leakage fixture')
