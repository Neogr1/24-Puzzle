"""Choose 3 passes on one residual cohort and score only on the other."""
import csv
from itertools import combinations
from probe import dest

def choose(paths, n=3):
    hits={}
    costs={}
    for f in paths:
        with open(dest/f) as stream:
            for row in csv.DictReader(stream):
                case=int(row['case'])
                k=int(row['profile']),int(row['schedule'])
                hits.setdefault(k,set())
                if row['path']: hits[k].add(case)
                costs.setdefault(k,{})[case]=int(row['expanded'])
    ids=set(next(iter(costs.values())))
    assert len(ids)==36 and all(set(d)==ids for d in costs.values())
    for dev in [True,False]:
        train={i for i in ids if (i>=40000)==dev}
        test=ids-train
        def score(passes,pool):
            return len(pool & set.union(*(hits[k] for k in passes))),sum(costs[k][i] for k in passes for i in pool)
        def key(passes):
            count,total=score(passes,train)
            return -count,total,passes
        choice=min(combinations(sorted(hits),n), key=key)
        print('train',len(train),choice,score(choice,train),'test',len(test),score(choice,test))
if __name__=='__main__':
    choose(['probes.csv'])
    choose(['probes.csv','offsets.csv'])
