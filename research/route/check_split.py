"""Replay archived paths and score the three runs without pooling their best paths."""
from split import data,audit,cut,all_inputs,corpus
from inputs import ROOT
from collections import Counter,defaultdict
from statistics import mean
from score import sign

def main():
    if not __debug__:raise RuntimeError("assertions required")
    boards=list(data())
    old={tuple(b) for _,_,*b in corpus()}
    fresh={tuple(b) for i,_,*b in boards if i>=40000}
    assert len(fresh)==240 and not fresh&old
    shards=defaultdict(set)
    for j in range(19):
        for p in range(cut(j),cut(j+1)):
            i=boards[p][0]
            assert (i>=40000)==(546<=p<786)
            if i<40000:shards[i%10000].add(j)
    assert len(shards)==546
    print("distinct shards",Counter(map(len,shards.values())),sorted(i for i,v in shards.items() if len(v)<3))
    d=audit([ROOT/f'benchmarks/relative_route/split_{j}.csv' for j in range(1,5)])
    opt={i:k for i,k,*b in all_inputs() if i<=1050}
    for lo,hi in [(1,496),(1001,1050)]:
        misses=Counter()
        for i in range(lo,hi+1):
            misses[i]=sum(int(d[j*10000+i][31]['length'])!=opt[i] for j in (1,2,3))
        print(hi,'miss frequency',sorted(Counter(misses.values()).items()))
        print("varying lengths",[(i,[int(d[j*10000+i][31]["passes"]) for j in (1,2,3)]) for i,m in misses.items() if 0<m<3])
    pairs=[p for i,p in d.items() if i>=40000]
    delta=[int(p[31]['length'])-int(p[29]['length']) for p in pairs]
    print('paired differences',Counter(delta),'mean',mean(delta),'p',sign(sum(v<0 for v in delta),sum(v>0 for v in delta)))
    print('new lower certificates',sum(p[31]['length']==p[31]['lower'] for p in pairs))
    print('over budget',sum(float(r['seconds'])>5 or int(r['rss_kib'])>2097152 for p in d.values() for r in p.values()))
if __name__=='__main__': main()
