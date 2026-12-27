from bench import *
for name in ['screen','tune','spread','refine','turn']:
    data=list(csv.DictReader(open(name+'.csv')))
    by={}
    for r in data:by.setdefault(int(r['model']),{})[r['case']]=r
    for k,rs in sorted(by.items()):
        print(name,k,end=' ')
        for col in ['first','four','length']:
            ds=[int(by[0][i][col])-int(r[col])for i,r in rs.items()if int(by[0][i][col]) and int(r[col])]
            print(col,len(ds),round(st.mean(ds),3),end=' ')
        print('sec',round(st.mean(float(r['seconds'])for r in rs.values()),3))
    for metric in ['first','four','length']:
        ds=[int(r[metric])-min(int(a[i][metric])for a in by.values()if int(a[i][metric])) for i,r in by[0].items()if int(r[metric])]
        print(name,metric,'hindsight',len(ds),round(st.mean(ds),3))
