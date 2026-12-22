from reserve import corpus,check,random_boards,kind,seen_boards,sys,csv
from measure import dest
from pathlib import Path
from score import sign
def fresh():
    seen=seen_boards()|{tuple(b)for i,u,*b in corpus()}
    rows=[(i,u,*b)for i,u,*b in random_boards(202612230110,160,seen) if kind(i)=='uniform']
    assert len(rows)==80
    return [(i,-1,*b)for i,(_,u,*b)in enumerate(rows,1)]
if __name__=='__main__':
    if sys.argv[1:]==['--input']:
        for r in fresh():print(*r)
    else:
        path=dest/'new80.csv'
        d=check(sys.argv[1:] or [path],{i:b for i,u,*b in fresh()},[25,29],walk_ids=False)
        dif=[int(p[25]['length'])-int(p[29]['length']) for p in d.values()]
        w,l=sum(x>0 for x in dif),sum(x<0 for x in dif)
        print('new80',w,dif.count(0),l,'saved',sum(dif),'sign p',sign(w,l))
        for m in [25,29]:
            print(m,'max sec',max(float(p[m]['seconds'])for p in d.values()),'rss KiB',max(int(p[m]['rss_kib'])for p in d.values()))
        if sys.argv[1:]:
            with open(path,'w') as f:
                wr=csv.DictWriter(f,list(d[1][25]),lineterminator='\n')
                wr.writeheader()
                wr.writerows(d[i][m]for i in sorted(d)for m in (25,29))
