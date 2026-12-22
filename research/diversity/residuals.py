"""Describe intersections of unsolved gaps, never aggregate best-per-board timings."""
from corpus import ROOT,corpus
from pathlib import Path
from score import replay
import csv,statistics
base=ROOT/'benchmarks/relative_full'
out=base.parent/'relative_diversity'
inputs={i:(k,b) for i,k,*b in corpus() if i<=496}
def read(name,root=out):
    tab={}
    for r in csv.DictReader((root/(name+'.csv')).open()):
        i=int(r['case'])
        if i not in inputs:continue
        k,b=inputs[i]
        assert int(r['opt'])==k and len(r['path'])==int(r['length'])>=k
        assert i not in tab
        replay(b,r['path'])
        tab[i]=r
    assert tab.keys()==inputs.keys()
    return tab
def missed(tab,key='length'):
    return {i for i,p in tab.items() if int(p[key])!=inputs[i][0]}
def distance(b):
    return sum(abs(u//5-v//5)+abs(u%5-v%5) for u,v in enumerate(b) if v!=24)
def show(tab):
    n=len(tab)
    length=[int(r['length']) for r in tab.values()]
    extra=sum(length)-sum(k for k,b in inputs.values())
    return (n-len(missed(tab)),extra,round(statistics.mean(length),4))
if __name__=='__main__':
    import sys
    sys.path.insert(0,str(ROOT/'research/neighbors'))
    from boards import boards
    b={i:s for i,k,*s in boards()}
    for start,end in [(1,496),(1001,1050),(4001,4094),(5001,5160)]:
        print(start,end,'mean MD',round(statistics.mean(distance(b[i]) for i in range(start,end+1)),4))
    before=missed(read('long',base))&missed(read('learned_10',base))
    after=read('arm_12')
    print('two earlier 30s failures',sorted(before))
    print('recovered',sorted(before-missed(after)),'new misses',sorted(missed(after)-before))
    print('shortened by new stage',sorted(missed(after,'relative')-missed(after,'rev')))
    print('shortened by tail',sorted(missed(after,'rev')-missed(after)))
    print('mean duration of tail %.3f'%statistics.mean(float(v['tail_s']) for v in after.values()))
    unchanged=[read('rank_9',base),read('arm_9'),read('edge_9')]
    print('5s controls, exact / extra / mean length',list(map(show,unchanged)))
    core=set.intersection(*[missed(t) for t in unchanged])
    print('missed by all three 5s controls',len(core))
    for key in ['arm_15','arm_16','edge_17','edge_18','edge_19','ten','arm_12']:
        tab=read(key)
        print(key,show(tab),'recovered among repeat misses',len(core-missed(tab)),'unresolved among repeat misses',sorted(core&missed(tab)))
    for tag in ('arm','edge'):
        group=[9,14,15,16] if tag=='arm' else [9,17,18,19]
        tests={j:read(f'{tag}_{j}') for j in group}
        for j in group:
            print(tag,j,'only model matching',len(set.intersection(*(missed(t) for m,t in tests.items() if m!=j))-missed(tests[j])))
        print(tag,'same first four pass lengths',sum(tests[9][i]['relative']==tests[group[-1]][i]['relative'] for i in inputs))
        print(tag,'all fail',sorted(set.intersection(*(missed(t) for t in tests.values()))))
