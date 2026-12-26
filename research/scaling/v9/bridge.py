from test9 import *
def pair(name,run):
    b,d=source(7,name)
    rows=list(csv.DictReader(open(name+'.csv')))
    x,y=[{int(r['case']):r for r in rows if int(r['model'])==a}for a in [0,63]]
    assert b.keys()==x.keys()==y.keys()
    fn='bridge_'+name+'.csv'
    if run:
        data=''.join(' '.join(map(str,[i,*b[i],x[i]['path'],y[i]['path']]))+'\n' for i in b)
        p=subprocess.run(['/tmp/join'],input=data,text=True,capture_output=True,check=True)
        with open(fn,'w') as f:
            w=csv.writer(f,lineterminator='\n');w.writerow(['case','calls','seconds','path'])
            w.writerows(line.split()for line in p.stdout.splitlines())
    raw=list(csv.DictReader(open(fn)))
    assert len(raw)==len(b)
    for i,r in zip(b,raw):
        assert i==int(r['case'])
        check(b[i],r['path'],7)
        r['sum']=float(x[i]['seconds'])+float(y[i]['seconds'])+float(r['seconds'])
        r['public']=d[i];r['shorter']=min(int(x[i]['length']),int(y[i]['length']))
        assert len(r['path'])<=r['shorter'] and r['sum']<=10
    return raw
if __name__=='__main__':
    rows=[]
    for name in sys.argv[2:]:rows+=pair(name,sys.argv[1]=='run')
    a={int(x['case']):x['public']for x in rows}
    b={int(x['case']):x['shorter']for x in rows}
    c={int(x['case']):len(x['path'])for x in rows}
    report(a,b,'independent vs public')
    report(a,c,'bridge vs public')
    report(b,c,'bridge vs independent')
    print(sum(a.values()),sum(b.values()),sum(c.values()),max(x['sum']for x in rows),sum(int(x['calls'])for x in rows))
