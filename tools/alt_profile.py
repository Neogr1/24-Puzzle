"""Earliest alternate repair only. Keep discovery and replication data separate."""
from pathlib import Path
from score_corner import repo
import csv,sys
from collections import Counter
def profile(path,mode):
    total=Counter();wins=Counter();saves=Counter()
    for a in csv.DictReader(path.open()):
        if a['mode']!=mode:continue
        seg=a['segments'].split(';')[0]
        if not seg or seg.startswith('F'):continue
        cut,n,g,v,t,first,stamp,alt,p,part=seg[1:].split(':')
        if alt!='1':continue
        e=len(p)-len(a['original']);n=int(n)
        gain=max(0,n-int(v)-e)
        for key in [seg[0],'extra'+str(e),'slack20+' if int(g)-e>=20 else 'slack<20','fixed16+' if len(p)-n>=16 else 'fixed<16','length110+' if n>=110 else 'length<110']:
            total[key]+=1;wins[key]+=int(gain>0);saves[key]+=gain
    print(mode,'first alternate attempts / wins / saved',[(k,total[k],wins[k],saves[k]) for k in sorted(total)])
if __name__=='__main__':
    root=repo/'docs/research'
    profile(root/'archive-raw.csv','first')
    profile(root/'alt-raw.csv','first30')

def policy(path,mode):
    by={(int(a['case']),a['mode']):a for a in csv.DictReader(path.open())}
    for high in (True,False):
        ids=[]
        for (i,m),a in by.items():
            if m!=mode:continue
            seg=a['segments'].split(';')[0]
            if not seg or seg.startswith('F'):continue
            cut,n,g,v,t,first,stamp,alt,p,part=seg[1:].split(':')
            if alt=='1' and (int(g)-len(p)+len(a['original'])>=20)==high:ids.append(i)
        d=[len(by[i,'cap30']['path'])-len(by[i,mode]['path']) for i in ids]
        print(mode,'high' if high else 'low',len(ids),'W/T/L/net',sum(x>0 for x in d),d.count(0),sum(x<0 for x in d),sum(d))
if __name__=='__main__':
    policy(root/'archive-raw.csv','first')
    for m in ('first30','first10'):policy(root/'alt-raw.csv',m)
