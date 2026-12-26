from evaluate import *
for name,tag,arms in [('hard','hard',[0,6,10]),('screen','dev',range(8)),('choose','dev',[0,1,2,3,4,5,6,7,8,10,11,12,13,14,25,26]),('fixed','dev2',[0,1,2,3,6,10]),('paired','paired',[0,1])]:
    b,d=source(7,tag)
    rows=list(csv.DictReader(open(name+'.csv')))
    assert len(rows)==len(b)*len(arms) and {(int(r['case']),int(r['model']))for r in rows}=={(i,a)for i in b for a in arms}
    for r in rows:
        i=int(r['case'])
        assert len(r['path'])==int(r['length']) and int(r['public'])==d[i]
        if name=='hard':assert int(r['expanded'])==3000000 and int(r['lower'])>=220
        elif name=='fixed':assert int(r['expanded'])==2000000
        else:assert float(r['seconds'])<5
        check(b[i],r['path'],7)
    print(name,len(rows),'paths ok')
    group=[r for r in rows if r['model']=='1']
    print('roots repeats queries hits',*[sum(int(r[k])for r in group)for k in ['roots','repeats','queries','hits']])
    if name in ('fixed','paired'):
        for label,ids in [('all',b),('public',[i for i in b if i<1000]),('uniform',[i for i in b if i>=1000])]:
            cols=[{int(r['case']):int(r['length'])for r in rows if int(r['model'])==a and int(r['case']) in ids}for a in range(2)]
            report(*cols,label)
        print('expanded',*[sum(int(r['expanded'])for r in rows if int(r['model'])==a)for a in [0,1]])
cols=[{int(r['case']):int(r['length'])for r in csv.DictReader(open('hard.csv'))if int(r['model'])==a}for a in [0,6,10]]
print('oracle only',st.mean(min(c[i]for c in cols)for i in cols[0]),sum(min(c[i]for c in cols)<cols[0][i] for i in cols[0]))
