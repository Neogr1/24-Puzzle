"""Offline set cover on nine development misses. Cost is expanded nodes, not wall time."""
from probe_report import out, opt
import csv,collections,statistics as st
def analyze():
    probes=collections.defaultdict(dict)
    for r in csv.DictReader(open(out/'scale.csv')):
        key=tuple(int(r[x])for x in ('variant','first','period','width'))
        probes[key][int(r['case'])]=r
    cases=sorted(next(iter(probes.values())))
    assert len(probes)==117 and len(cases)==9 and all(sorted(g)==cases for g in probes.values())
    dp={0:(0,[])}
    for key,g in sorted(probes.items()):
        active=sum(1<<j for j,i in enumerate(cases) if len(g[i]['path'])==opt[i])
        if not active:continue
        cost=sum(int(r['expanded']) for r in g.values())
        for done,(work,prior) in list(dp.items()):
            nxt=done|active
            if nxt not in dp or dp[nxt][0]>work+cost:dp[nxt]=(work+cost,prior+[key])
    for requirement in ('public','all'):
        ix=[j for j,i in enumerate(cases) if requirement=='all' or i<=496]
        mask=sum(1<<j for j in ix)
        for n in range(1,len(ix)+1):
            options=[(c,s,h) for h,(c,s) in dp.items()if (h&mask).bit_count()>=n]
            if not options:break
            c,s,h=min(options)
            print(requirement,n,'mean expansions across nine',round(c/len(cases)),'passes',s,'miss',[cases[j]for j in ix if not ((h>>j)&1)])
if __name__=='__main__':analyze()
