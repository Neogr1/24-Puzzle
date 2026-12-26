import sys
sys.path.insert(0,'../v7')
from bench import public,uniform
from stats6 import *
root=Path('/tmp/deep')
def source(w,tag):
    states,d=public(w,root)
    if tag=='hard':
        def lower(b):
            def extra(seq):
                import bisect
                p=[]
                for t in seq:
                    j=bisect.bisect_left(p,t);p[j:j+1]=[t]
                return len(seq)-len(p)
            md=sum(abs(i%7-t%7)+abs(i//7-t//7)for i,t in enumerate(b)if t!=48)
            return md+2*sum(extra([t for i,t in enumerate(b)if t!=48 and f(i)==f(t)==k])for k in range(7)for f in (lambda u:u%7,lambda u:u//7))
        b=dict([(i,v)for i,v in uniform(7,621840,300).items()if lower(v)>=220][:48])
        assert len(set(map(tuple,b.values())))==48 and not set(map(tuple,b.values())).intersection(map(tuple,states))
        return b,dict.fromkeys(b,-1)
    if tag=='speed':
        b={i:states[i] for i in range(3,384,12)}
        b.update(list(source(7,'random628196')[0].items())[:32])
        assert len(b)==len(set(map(tuple,b.values())))==64
        return b,{i:d.get(i,-1) for i in b}
    if tag=='final':
        b={i:states[i] for i in range(5,384,12)}
        b.update(list(source(7,'random737158')[0].items())[:32])
        assert len(b)==len(set(map(tuple,b.values())))==64
        return b,{i:d.get(i,-1) for i in b}
    if tag=='paired':
        b={i:states[i]for i in range(2,288,12)}
        b.update(list(source(7,'random951298')[0].items())[:24])
        assert len(b)==len(set(map(tuple,b.values())))==48
        return b,{i:d.get(i,-1) for i in b}
    if tag in ('dev','short','dev2'):
        b=uniform(w,781089,12) if tag!='dev2' else uniform(w,212386,16)
        b.update({i:states[i]for i in (range(6,12*12,12)if tag!='dev2' else range(4,16*12,12))})
        order=list(b);mid=len(order)//2
        b={k:b[k] for pair in zip(order[:mid],order[mid:])for k in pair}
        if tag=="short":b=dict(list(b.items())[:16])
    elif tag.startswith('random'):
        b=uniform(w,int(tag[6:]),48)
        old={tuple(s)for s in states+list(uniform(w,781089,32).values())}
        old.update(tuple(map(int,line.split()[:-1]))for line in open('../v5/second%d.txt'%w))
        assert not old.intersection(tuple(v)for v in b.values())
    else:
        b={i:states[i]for i in range(500)if i%12 in [int(a) for a in tag[1:].split('_')]}
    return b,{i:d.get(i,-1) for i in b}
def compare(rows,verbose=True):
    base={}
    for a in sorted(set(int(x['model'])for x in rows)):
        sub=[x for x in rows if int(x['model'])==a]
        vals={int(r['case']):int(r['length'])for r in sub}
        pub={int(r['case']):int(r['public'])for r in sub if int(r['public'])>=0}
        assert len(vals)==len(sub) and min(vals.values())>=0
        if not base:base=vals
        assert base.keys()==vals.keys()
        delta=[base[i]-vals[i]for i in base]
        groups=[[base[i]-vals[i] for i in base if (i<1000)==x]for x in [True,False]]
        print(a,len(vals),'avg %.3f'%st.mean(vals.values()),'saved',round(st.mean(delta),3),*[round(st.mean(g),3) if g else None for g in groups],'W/T/L',sum(v>0 for v in delta),delta.count(0),sum(v<0 for v in delta),'passes',round(st.mean(int(r['passes'])for r in sub)),flush=True)
        if verbose:
            if pub:report(pub,{i:vals[i]for i in pub},'vs public')
            if a:report(base,vals,'vs v11')
            print('max seconds/MiB',max(float(x['seconds']) for x in sub),max(int(x['rss_kib'])for x in sub)/1024)
def trial(w,tag,secs,name,arms,exe):
    b,d=source(w,tag)
    def worker(c):
        rows=[]
        ids=list(b)[c::8]
        for a in arms[c%len(arms):]+arms[:c%len(arms)]:
            seq=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n'for i in ids)
            p=subprocess.run([ 'taskset','-c',str(c),exe if a or 'fixed' in exe else '/tmp/v11mem',str(w),str(secs),str(a if a or 'fixed' in exe else 5)],cwd='.',input=seq,capture_output=True,text=True,check=True)
            rr=list(csv.DictReader(p.stdout.splitlines()));assert len(rr)==len(ids)
            for i,r in zip(ids,rr):
                assert int(r['case'])==i and len(r['path'])==int(r['length']) and (float(r['seconds'])<5 or 'fixed' in exe)
                check(b[i],r['path'],w)
                rows.append(dict(dict(model=a,public=d[i],roots=0,repeats=0,queries=0,hits=0),**r))
        return rows
    with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(worker,range(8)),[])
    with open(name+'.csv','w')as f:
        out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');out.writeheader();out.writerows(rows)
    compare(rows,tag!='dev')
if __name__=='__main__':
    exe,name,w,tag,t,*arms=sys.argv[1:]
    trial(int(w),tag,float(t),name,list(map(int,arms)),exe)
