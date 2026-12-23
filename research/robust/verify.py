"""Verify archives with one completely separate runner group per repeat."""
from test32 import ROOT,Path,csv,data,audit,all_inputs
from collections import defaultdict,Counter
from statistics import mean
def main():
    if not __debug__:raise RuntimeError('assertions required')
    folder=ROOT/'benchmarks/relative_robust'
    runners=defaultdict(set)
    for k,(i,u,*b) in enumerate(data()):
        if i<40000:runners[i%10000].add(k//103)
    assert len(runners)==546 and all(len(v)==3 for v in runners.values())
    env=list(csv.DictReader(open(folder/'env.csv')))
    assert len(env)==18 and len({r['revision']for r in env})==1
    d=audit([folder/f'robust_{j}.csv' for j in range(1,5)])
    opt={i:k for i,k,*b in all_inputs() if i<=1050}
    for i in [48,143,351,420,1012,1014,1018,1048]:
        print(i,opt[i],[(p['length'],p['passes'],p['beam_e'])for p in [d[10000*j+i][32]for j in (1,2,3)]])
    for j in range(1,4):
        diff=[int(d[j*10000+i][32]['length'])-opt[i] for i in sorted(opt)]
        print('known gate',j,not any(diff[:496]) and diff[496:].count(0)>=49 and max(diff)<=2 and all(float(d[j*10000+i][32]['seconds'])<=5 and 0<int(d[j*10000+i][32]['rss_kib'])<=2097152 for i in opt))
    print('mean load',mean(float(x['load5_s'])for x in env))
if __name__=='__main__':main()
