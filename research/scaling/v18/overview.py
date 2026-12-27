from bench import *
for name in ['screen','tune','confirm','matched','final']:
    raw=list(csv.DictReader(open(name+'.csv')))
    a={r['case']:r for r in raw if r['model']=='0'}
    b={r['case']:r for r in raw if r['model']=='31'}
    if not b:continue
    for label,ids in [('public',[i for i in a if int(i)<1000]),('uniform',[i for i in a if int(i)>=1000])]:
        ds=[int(a[i]['length'])-int(b[i]['length'])for i in ids]
        print(name,label,len(ds),sum(ds),round(st.mean(ds),3))
