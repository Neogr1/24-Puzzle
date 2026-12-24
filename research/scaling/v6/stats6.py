from run import *
def report(a,b,name):
    assert a.keys()==b.keys()
    ds=[b[i]-a[i]for i in sorted(a)]
    rng=random.Random(19653)
    n=len(ds)
    q=sorted(sum(rng.choices(ds,k=n))/n for _ in range(10000))
    w=sum(d<0 for d in ds);l=sum(d>0 for d in ds)
    p=min(1,2*sum(math.comb(w+l,k)for k in range(min(w,l)+1))/2**(w+l))
    print(name,n,'means %.3f -> %.3f (%+.3f%%), delta %+.3f [%.3f,%.3f]'%(st.mean(a.values()),st.mean(b.values()),100*(sum(b.values())/sum(a.values())-1),st.mean(ds),q[249],q[9749]),'W/T/L',w,n-l-w,l,'p %.5f'%p,'P90,max',sorted(ds)[math.ceil(n*.9)-1],max(ds))
if __name__=='__main__':
    w=int(sys.argv[1]);groups=sys.argv[2:]
    raw=[r for k in groups for r in csv.DictReader(open(f'{k}/out{w}.csv'))]
    refs={int(r['case']):int(r['public'])for r in raw}
    models=sorted({int(r['model']) for r in raw})
    assert len(refs)*len(models)==len(raw)
    base={}
    for a in models:
        rows=[r for r in raw if int(r['model'])==a]
        vals={int(r['case']):int(r['length'])for r in rows}
        assert min(vals.values())>=0
        print(w,a,'max seconds/RSS MiB %.5f %.2f'%(max(float(r['seconds'])for r in rows),max(int(r['rss_kib'])for r in rows)/1024))
        report(refs,vals,'vs public')
        if base:report(base,vals,'vs first')
        else:base=vals
