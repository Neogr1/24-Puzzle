"""Validate a complete two-arm corpus and report per-board differences."""
import csv,sys,math,statistics as st,pathlib,collections
def replay(board,path):
    b=board.copy()
    assert sorted(b)==list(range(25))
    for m in path:
        z=b.index(24)
        q=z+dict(L=-1,R=1,U=-5,D=5)[m]
        assert 0<=q<25 and abs(q%5-z%5)+abs(q//5-z//5)==1
        b[z],b[q]=b[q],b[z]
    assert b==list(range(25))
def sign(w,l):return min(1.,2*sum(math.comb(w+l,i) for i in range(min(w,l)+1))/2**(w+l))
def score(src,folder,output,alt=7):
    inputs={}
    for line in open(src):
        if line.startswith('#') or not line.strip():continue
        i,k,*b=map(int,line.split())
        assert len(b)==25 and i not in inputs
        inputs[i]=(k,b)
    assert len(inputs)==496
    pairs=collections.defaultdict(dict)
    for path in sorted(folder.glob('pair_*.csv')):
        for r in csv.DictReader(open(path)):
            i=int(r['case']); arm=int(r['mode'])
            assert arm in (0,alt) and arm not in pairs[i]
            k,board=inputs[i]
            assert int(r['opt'])==k
            size=int(r['length'])
            assert len(r['path'])==size and int(r['lower'])<=k<=size and (size-k)%2==0
            assert int(r['beam'])>=int(r['rev'])>=size
            assert 0<float(r['seconds'])<60
            replay(board,r['path'])
            pairs[i][arm]=r
    assert pairs.keys()==inputs.keys() and all(set(x)=={0,alt} for x in pairs.values())
    cols=list(pairs[1][0])
    with open(output,'w') as f:
        w=csv.DictWriter(f,cols,lineterminator='\n')
        w.writeheader()
        for i,p in sorted(pairs.items()):w.writerows([p[0],p[alt]])
    for mode in [0,alt]:
        rows=[pairs[i][mode] for i in inputs]
        errors=[int(r['length'])-int(r['opt']) for r in rows]
        ts=[float(r['seconds']) for r in rows]
        print('mode',mode,'exact',errors.count(0),'errors',dict(collections.Counter(errors)),'mean_extra',round(st.mean(errors),6),'worst',max(errors),'s',round(st.mean(ts),4),'max',max(ts),'late',sum(t>30 for t in ts),'peak KiB',max(int(r['rss_kib']) for r in rows))
    changes=collections.Counter()
    for stage in ['beam','rev','length']:
        delta=[int(p[0][stage])-int(p[alt][stage]) for p in pairs.values()]
        w=sum(d>0 for d in delta);l=sum(d<0 for d in delta)
        print(stage,w,delta.count(0),l,'saved',sum(delta),'sign p',sign(w,l))
    for i,p in pairs.items():
        changes[tuple(int(p[m]['length'])==inputs[i][0] for m in (0,alt))]+=1
    print('exact transitions',dict(changes))
if __name__=='__main__':score(sys.argv[1],pathlib.Path(sys.argv[2]),sys.argv[3],int(sys.argv[4]) if len(sys.argv)>4 else 7)
