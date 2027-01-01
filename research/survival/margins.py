"""Check every recovered path and compare the zero-weight replay to the archive."""
import csv
from pathlib import Path
from statistics import mean, median
import sys
from probe import residual, replay, dest

def read(files):
    for path in files:
        with open(path) as stream:
            yield from csv.DictReader(stream)

def audit(files):
    boards = {i:(u,rest[:-1]) for i,u,*rest in residual()}
    keys = {(i,s) for i in boards for s in range(10)}
    old = {(int(r['case']),int(r['schedule'])):r for r in read([dest/'probes.csv'])
           if r['profile']=='0'}
    assert len(boards)==36 and set(old)==keys
    missed = set(boards) - {int(r['case']) for r in read([dest/'probes.csv', dest/'offsets.csv'])
                            if r['path']}
    assert len(missed)==9
    rows = {}
    terms = ('gap','pdb','tile','block','edge','access')
    for r in read(files):
        i,s,w = key = tuple(int(r[k]) for k in ('case','schedule','profile'))
        assert key not in rows and int(r['expanded'])>0
        u,b = boards[i]
        if r['path']:
            replay(b,r['path'])
            assert len(r['path']) < u and (u-len(r['path']))%2==0
        if not w:
            assert all(r[k]==old[i,s][k] for k in ('lost','expanded','path')), key
        gap,pdb,tile,block,edge,access = (int(r[t]) for t in terms)
        assert 0<=int(r['lost'])<u and gap>=0
        assert gap==pdb+tile+block+edge+w*access
        if not int(r['lost']):
            assert r['path'] and not any(int(r[t]) for t in terms)
        rows[key] = r
    assert set(rows)=={(i,s,w) for i,s in keys for w in (0,40,100)}
    for w in (0,40,100):
        arm = [rows[i,s,w] for i,s in keys]
        wins = sum(bool(rows[i,s,w]['path']) and not old[i,s]['path'] for i,s in keys)
        losses = sum(bool(old[i,s]['path']) and not rows[i,s,w]['path'] for i,s in keys)
        hit = {int(r['case']) for r in arm if r['path']}
        print('weight',w,'hits',sum(bool(r['path']) for r in arm),'boards',len(hit),
              'new vs 50',sorted(hit & missed),'paired W/L',wins,losses,
              'expanded',sum(int(r['expanded']) for r in arm))
        for name,pool in [('all',boards),('missed',missed)]:
            lost = [r for r in arm if int(r['case']) in pool and int(r['lost'])]
            print(name, 'lost',len(lost), 'median depth',median(int(r['lost']) for r in lost),
                  'gap median',median(int(r['gap']) for r in lost),
                  'gap <= 1596',sum(int(r['gap'])<=1596 for r in lost),
                  'mean terms',{t:round(mean(int(r[t]) for r in lost),2) for t in terms})
    return rows

if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    if sys.argv[1]=='--archive':
        audit([dest/'margins.csv'])
    else:
        folder=Path(sys.argv[1])
        rows=audit(sorted(folder.glob('trial_*.csv')))
        with open(folder/'margins.csv','w') as stream:
            writer=csv.DictWriter(stream,list(next(iter(rows.values()))),lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows[k] for k in sorted(rows))
