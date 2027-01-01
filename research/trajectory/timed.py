"""Paired schedule test. Never pass labels, bounds or original IDs to C++."""
import csv
import sys
from pathlib import Path
from statistics import mean
from bench import ARCHIVE, all_inputs, data, replay, residual, sign

def inputs():
    batches=data()
    rows=[('uniform',3001+i,None,b) for i,b in enumerate(batches['timed'])]
    for i,u,*tail in residual():
        rows.append(('residual',i,u-2,tail[:-1]))
    target={48,143,351,420,1012,1014,1018,1048,1001,1002,1003,1004}
    rows.extend(('public',i,k,b) for i,k,*b in all_inputs() if i in target)
    assert len({tuple(b) for _,_,_,b in rows})==len(rows)==128
    return rows


def audit(files,cases,modes=(33,34)):
    results={}
    for file in files:
        with open(file) as stream:
            for r in csv.DictReader(stream):
                i,m=int(r['case']),int(r['mode'])
                assert 0<=i<len(cases) and m in modes and (i,m) not in results
                group,_,reference,board=cases[i]
                n=len(r['path'])
                replay(board,r['path'])
                assert int(r['opt'])==-1 and 0<int(r['lower'])<=n==int(r['length'])
                assert n<=int(r['relative'])<=int(r['beam']) and float(r['seconds'])>0
                if group=='public':assert int(r['lower'])<=reference<=n
                if reference is not None:assert (n-reference)%2==0
                results[i,m]=r
    assert len(results)==len(modes)*len(cases)
    for group in ('uniform','residual','public'):
        ids=[i for i,c in enumerate(cases) if c[0]==group]
        print(group,len(ids))
        for m in modes:
            rows=[results[i,m] for i in ids]
            avg=lambda field:round(mean(float(r[field]) for r in rows),5)
            print(m,'seed',avg('beam'),'opening',avg('relative'),'length',avg('length'),
                  'seconds',avg('seconds'),'max',max(float(r['seconds']) for r in rows),
                  'over 5s',sum(float(r['seconds'])>5 for r in rows),
                  'passes',avg('passes'),'peak KiB',max(int(r['rss_kib']) for r in rows))
            if group!='uniform':
                print('matched or shorter', [cases[i][1] for i in ids
                      if int(results[i,m]['length'])<=cases[i][2]])
        for ref in modes[:-1]:
            candidate=modes[-1]
            for field in ('relative','length'):
                diff=[int(results[i,candidate][field])-int(results[i,ref][field]) for i in ids]
                assert all(d%2==0 for d in diff)
                w,l=sum(d<0 for d in diff),sum(d>0 for d in diff)
                print(candidate,'vs',ref,field,'W/T/L',w,diff.count(0),l,'saved',-sum(diff),'p',round(sign(w,l),5))
                if field=='length' and l:
                    print('regressions (id, before, after)', [
                        (cases[i][1],results[i,ref][field],results[i,candidate][field])
                        for i,delta in zip(ids,diff) if delta>0])
    return results

if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    cases=inputs()
    if len(sys.argv)==1:
        for *_,b in cases:print(*b)
    elif sys.argv[1]=='--archive':
        audit([ARCHIVE/'timed.csv'],cases)
    else:
        folder=Path(sys.argv[1])
        rows=audit(sorted(folder.glob('run_*.csv')),cases)
        with open(folder/'timed.csv','w') as stream:
            writer=csv.DictWriter(stream,list(next(iter(rows.values()))),lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows[k] for k in sorted(rows))
