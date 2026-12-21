"""Separate exact-length gains, regressions, path savings, and stage effects."""
from report import read_file
import sys, pathlib, statistics
p=pathlib.Path(sys.argv[1])
for tag,control,variant in [('pilot','base','new'),('quick','base','new'),('quick','base','cached'),('quick','new','cached')]:
    a=read_file(p/f'{tag}_{control}.csv')
    b=read_file(p/f'{tag}_{variant}.csv')
    assert a.keys()==b.keys()
    print(tag,control,variant)
    ids=sorted(a)
    for label,keys in [('all', ids),('public',[i for i in ids if i<1000]),('Korf',[i for i in ids if 1000<i<2000]),('Uniform',[i for i in ids if i>2000])]:
        if not keys:continue
        def length(r,i):return len(r[i]['path'])
        w=sum(length(b,i)<length(a,i) for i in keys)
        l=sum(length(b,i)>length(a,i) for i in keys)
        print(label,'WTL',w,len(keys)-w-l,l,'mean',*[round(statistics.mean(length(v,i) for i in keys),4) for v in (a,b)])
        known=[i for i in keys if int(a[i]['opt'])>=0]
        if known:
            good=[{i for i in known if length(r,i)==int(a[i]['opt'])} for r in (a,b)]
            plus,minus=len(good[1]-good[0]),len(good[0]-good[1])
            print('exact',len(known),*map(len,good),'gained/lost',plus,minus,'extra',*[sum(length(r,i)-int(a[i]['opt']) for i in known) for r in (a,b)])
    print('mean reverse expansions',*[round(statistics.mean(int(r[i]['rev_e']) for i in ids)) for r in (a,b)])
