from bench import *
def tails(name):
    raw=list(csv.DictReader(open(name+'.csv')))
    a,b=[{int(r['case']):int(r['length']) for r in raw if r['model']==k}for k in ('0','31')]
    diff=sorted((a[i]-b[i],i)for i in a)
    print(name,'saved,case')
    print('largest savings',diff[-5:][::-1],'largest losses',diff[:5])
    print('saved',sum(x for x,i in diff),'median',st.median(x for x,i in diff),'excluding best single',sum(x for x,i in diff[:-1]))
    for k in ('0','31'):
        rows=[r for r in raw if r['model']==k]
        print(k,'nodes',round(st.mean(int(r['expanded'])for r in rows)),'mean s',round(st.mean(float(r['seconds'])for r in rows),4),'mean passes',round(st.mean(int(r['passes'])for r in rows),2))
if __name__=='__main__':
    for name in ('matched','final'):tails(name)
