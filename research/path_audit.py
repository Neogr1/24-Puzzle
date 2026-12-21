"""Compare Rev8 paths to independent witnesses. Input dirs in order 49288509047 49244378521 49268352541 49208710223."""
import csv,sys,statistics as st, pathlib,collections,itertools,os
def walk(board,path):
    b=list(map(int,board.split()))
    states=[bytes(b)]
    for c in path:
        i=b.index(24)
        j=i+{'R':1,'L':-1,'D':5,'U':-5}[c]
        assert 0<=j<25 and abs(j%5-i%5)+abs(j//5-i//5)==1
        b[i],b[j]=b[j],b[i]
        states.append(bytes(b))
    assert b==list(range(25))
    return states
def spans(s,t):
    # shortest interval of the first solution that can be replaced by a shorter segment of the second
    b={x:i for i,x in enumerate(t)}
    common=[(j,b[x]) for j,x in enumerate(s) if x in b]
    return min((k-i,i,len(s)-1-k) for (i,u),(k,v) in itertools.combinations(common,2) if 0<=v-u<k-i)
def compare(dirs):
    models=collections.defaultdict(dict)
    for d in dirs:
        for f in pathlib.Path(d).glob('deepcubea496_*s/*.csv'):
            model=(d,f.stem.split('_')[0])
            for r in csv.DictReader(f.open()):
                assert len(r['path'])==int(r['length'])
                models[model][r['board']]=r
    ref=models[(dirs[0],'rev8')]
    assert len(ref)==496 and all(v.keys()==ref.keys() for v in models.values())
    states={b:walk(b,r['path']) for b,r in ref.items()}
    best={}
    for k,m in models.items():
        a=[]
        for b,r in m.items():
            w=walk(b,r['path'])
            if len(w)<len(states[b]):
                p=spans(states[b],w)
                a.append(p);best[b]=min(p,best.get(b,p))
        print(k,len(a))
    for ks in [[(dirs[0],'rev8'),(dirs[2],'wide256')],list(models)]:
        extra=[min(int(models[k][b]['length']) for k in ks)-int(r['known_optimal']) for b,r in ref.items()]
        print("oracle",len(ks),collections.Counter(extra),st.mean(extra))
    print('Rev8 gains' ,len(best),sorted(best.values()))
    for k,m in models.items():
        if k[1] not in ('guard100','wide256'):continue
        a=[spans(walk(b,r['path']),states[b]) for b,r in m.items() if len(states[b])-1<int(r['length'])]
        print('shorter Rev8 vs',k,len(a),'med span/prefix/suffix',list(map(st.median,zip(*a))),'<=30, <=60, >=80',sum(i<=30 for i,j,k in a),sum(i<=60 for i,j,k in a),sum(i>=80 for i,j,k in a))
if __name__=='__main__':compare(sys.argv[1:])
