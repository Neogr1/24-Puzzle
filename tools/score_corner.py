"""Replay both stages; intersect only whole-board bounds, not checkpoint bounds."""
import csv,sys,statistics as st,math
from collections import Counter,defaultdict
from pathlib import Path
from score_long_hard import repo,replay
fields='case mode cpu initial elapsed initial_lower lower original path segments events'.split()
def check(test,detail):
    if not test:raise ValueError(detail)
def boards(root,name):
    return {int(row[0]):list(map(int,row[2:])) for row in map(str.split,(root/(name+'.txt')).read_text().splitlines()) if row and row[0]!='#'}
def analyze(src,base,out):
    quick=boards(base,'quick496');hard=boards(base,'hard100')
    dev={**quick,**hard}
    check(len(dev)==585 and max(dev)<=2048 and len(hard)==117 and len(quick)==496,'membership')
    with open(base/'bounds.csv') as fp:prior={int(r['id']):r for r in csv.DictReader(fp) if int(r['id']) in dev}
    with open(base/'witnesses.csv') as fp:seeds={int(r['case']):r['path'] for r in csv.DictReader(fp) if int(r['case']) in dev}
    result={};segments=defaultdict(list);attempts=defaultdict(set);gains=defaultdict(set)
    for f in ([src] if src.is_file() else sorted(src.rglob('row-*.csv'))):
        with open(f) as fp:
            for line in csv.reader(fp):
                if line==fields:continue
                check(len(line)==len(fields),f)
                r=dict(zip(fields,line));i=int(r['case']);m=r['mode'];key=i,m
                check(i in dev and key not in result and m in (('control','repair') if i in hard else ('plain',)),key)
                for k in ['initial_lower','lower','cpu']:r[k]=int(r[k])
                for k in ['initial','elapsed']:r[k]=float(r[k])
                for k in ['original','path']:check(replay(dev[i],r[k]),key)
                pre=len(r['original']);u=len(r['path'])
                check(0<=r['initial_lower']<=r['lower']<=u<=pre and (pre-u)%2==0,key)
                check(0<r['initial']<=r['elapsed']<=(32 if m=='plain' else 122),key)
                ev=[(float(t),int(n)) for t,n in (v.split(':') for v in r['events'].split(';') if v)]
                check(ev and ev[-1][1]==u and all(0<=t<=r['elapsed']+.05 and n>=u and (n-u)%2==0 for t,n in ev),key)
                check(all(t<=s and a>b for (t,a),(s,b) in zip(ev,ev[1:])),key)
                if m!='repair':check(not r['segments'] and r['original']==r['path'],key)
                else:
                    length=pre
                    for v in r['segments'].split(';'):
                        if not v:continue
                        kind=v[0];attempts[kind].add(i)
                        if kind=='F':gain=length-int(v[2:])
                        else:
                            cut,n,slack,new,sec=v[1:].split(':')
                            cut,n,slack,new=map(int,(cut,n,slack,new))
                            check(kind in ('P','S') and 8<=cut<=length-8 and n==(cut if kind=='P' else length-cut) and 0<=new<=n and slack>=2 and float(sec)>=0,key)
                            gain=n-new
                        check(gain>=0 and gain%2==0,key)
                        if gain:gains[kind].add(i)
                        segments[kind].append(gain);length-=gain
                    check(length==u,key)
                r['ev']=ev;result[key]=r
    check(len(result)==702,'missing rows')
    lengths=defaultdict(dict);limits={};witnesses={};summary=[]
    for i in sorted(dev):
        old=prior[i];a=result[i,'repair' if i in hard else 'plain']
        orig=a['original'];d=len(orig);lo=int(old['lower']);hi=int(old['upper'])
        check(len(seeds[i])==hi and replay(dev[i],seeds[i]),i)
        lengths['5'][i]=int(old['rev8_length']);lengths['30'][i]=d
        paths=[seeds[i],orig];lower=max(lo,a['initial_lower']);prelo=lower+(d-lower)%2
        limits[i]=[lo,hi,prelo,min(hi,d)]
        if i in hard:
            c=result[i,'control'];check(c['cpu']!=a['cpu'],i)
            for m,r in [('continuous',c),('checkpoint',a)]:
                paths.append(r['path']);lower=max(lower,r['lower'])
                lengths[m][i]=len(r['path'])
                for t in (30,60,90,120):lengths[m+str(t)][i]=min(n for s,n in r['ev'] if s<=t)
        upper=min(map(len,paths));lower+=(d-lower)%2
        check(prelo<=min(hi,d) and lower<=upper and all((len(p)-upper)%2==0 for p in paths),i)
        witnesses[i]=min(paths,key=len);limits[i].extend([lower,upper])
        summary.append([i,int(i in quick),int(i in hard),lengths['5'][i],d,lengths['continuous'].get(i,''),lengths['checkpoint'].get(i,''),*limits[i]])
    out.mkdir(parents=True,exist_ok=True)
    with open(out/'corner-summary.csv','w') as fp:
        w=csv.writer(fp,lineterminator='\n');w.writerow('id quick hard rev8_5 rev8_30 control120 repair120 old_L old_U merged30_L merged30_U merged_L merged_U'.split());w.writerows(summary)
    with open(out/'corner-best.csv','w') as fp:
        w=csv.writer(fp,lineterminator='\n');w.writerow(['case','found','path']);w.writerows((i,1,s) for i,s in witnesses.items())
    for mode in ['plain','repair','control']:
        rr=[r for (i,m),r in result.items() if m==mode]
        print(mode,'mean/max time',st.mean(r['elapsed'] for r in rr),max(r['elapsed'] for r in rr),'over',sum(r['elapsed']>(30 if mode=='plain' else 120) for r in rr),'pre max',max(r['initial'] for r in rr))
    for label,ids in [('quick',quick),('hard',hard),('union',dev)]:
        for j in [0,2,4]:
            print(label,j,'mean L/U/gap,certified',*[round(st.mean(limits[i][k] for i in ids),4) for k in (j,j+1)],round(st.mean(limits[i][j+1]-limits[i][j] for i in ids),4),sum(limits[i][j]==limits[i][j+1] for i in ids),'beat old',sum(limits[i][j+1]<limits[i][1] for i in ids),'raise L',sum(limits[i][j]>limits[i][0] for i in ids))
        for k in (['5','30'] if label!='hard' else list(lengths)):
            print(label,k,round(st.mean(lengths[k][i] for i in ids),4))
        for old,new in ([('5','30'),('30','continuous'),('30','checkpoint'),('continuous','checkpoint')] if label=='hard' else [('5','30')]):
            diff=[lengths[old][i]-lengths[new][i] for i in ids];print(label,old,new,'win tie loss net',sum(d>0 for d in diff),diff.count(0),sum(d<0 for d in diff),sum(diff),Counter(diff))
    for k,v in segments.items():print(k,'boards, trials, successful trials, improved boards, total saved',len(attempts[k]),len(v),sum(x>0 for x in v),len(gains[k]),sum(v))
    print('unique checkpoint wins',len(gains['P']|gains['S']))
if __name__=='__main__':analyze(Path(sys.argv[1]),Path(sys.argv[2]) if len(sys.argv)>2 else repo/'benchmarks/uniform',Path(sys.argv[3]) if len(sys.argv)>3 else Path('corner-output'))
