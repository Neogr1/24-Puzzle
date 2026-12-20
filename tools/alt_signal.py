"""Post-hoc test of first local improvement as a signal for extending a repair."""
import csv
from collections import Counter
from score_corner import repo
def signal(path,mode):
    counts=Counter()
    for a in csv.DictReader(path.open()):
        if a['mode']!=mode:continue
        s=a['segments'].split(';')[0]
        if not s or s.startswith('F'):continue
        _,n,g,v,t,first,start,alt,p,part=s[1:].split(':')
        if alt!='1':continue
        old=len(a['original'])
        when=next((float(x.split(':')[0])-float(start) for x in a['events'].split(';') if x and int(x.split(':')[1])<old),1e9)
        if when<=10:continue
        if float(t)<=10:continue
        key='progress' if 0<=float(first)<=10 else 'none'
        counts[key]+=1
        if len(p)-int(n)+int(v)<old:
            counts[key+'_win']+=1
            print(mode,a['case'],first,round(when,2))
    print(mode,counts)
if __name__=='__main__':
    for name,m in [('archive','first'),('alt','first30')]:
        signal(repo/'docs/research'/(name+'-raw.csv'),m)
