"""Compare the 5-second portfolio with the full set of reference paths."""
from screen import audit,ROOT,csv
from collections import Counter
def main():
    if not __debug__:raise RuntimeError("assertions required")
    folder=ROOT/'benchmarks/relative_robust'
    env=list(csv.DictReader(open(folder/'holdout_env.csv')))
    assert len(env)==20 and len({r['revision']for r in env})==1
    d=audit(env[0]['revision'],sorted(folder.glob('screen_*.csv')))
    lengths={i:{m:int(r['length']) for m,r in p.items()} for i,p in d.items()}
    def branch(r):
        t=int(r['relative'])
        if t>=110:return 'long'
        return ('small' if t<102 else 'middle')+('_flat' if int(r['beam'])==t else '_improved')
    for name in ['all','long','small_flat','small_improved','middle_flat','middle_improved']:
        g=[i for i in d if name=='all' or branch(d[i][32])==name]
        errors=Counter()
        for i in g:
            a=lengths[i]
            if a[32]==min(a.values()):continue
            errors[tuple(m for m in [12,23,25]if a[m]<a[32])]+=1
        print(name,len(g),'misses',sum(errors.values()),errors)
    for modes in [(32,),(23,25,32),(12,32),(12,23,25,32)]:
        diff=[min(a[m]for m in modes)-min(a.values())for a in lengths.values()]
        print(modes,'match',diff.count(0),'sum',sum(diff),'max',max(diff))
    print('32 strictly shorter than all controls',sum(a[32]<min(a[12],a[23],a[25])for a in lengths.values()))
    print('certificates',sum(max(int(r['lower'])for r in p.values())==min(lengths[i].values())for i,p in d.items()))
if __name__=='__main__':main()
