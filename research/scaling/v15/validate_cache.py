from evaluate import *
def shallow(w):
    root=tuple(range(w*w))
    queue=[root];dist={root:0}
    for a in queue:
        z=a.index(w*w-1)
        if dist[a]>=10:continue
        for q in (z-1,z+1,z-w,z+w):
            if 0<=q<w*w and abs(z%w-q%w)+abs(z//w-q//w)==1:
                b=list(a);b[q],b[z]=b[z],b[q];b=tuple(b)
                if b not in dist:queue.append(b);dist[b]=dist[a]+1
    return queue,dist
if __name__=="__main__":
    for w in (7,):
        boards,dist=shallow(w)
        rng=random.Random(991)
        sample=[b for d in range(11)for b in rng.sample([b for b in boards if dist[b]==d],min(25,sum(dist[b]==d for b in boards)))]
        for t,bs in [(.30,sample),(1.0,[tuple(x)for x in list(read(w,'next')[0].values())[:6]])]:
            data=''.join(' '.join(map(str,[i,1,*b]))+'\n'for i,b in enumerate(bs))
            p=subprocess.run(['/tmp/verifycache',str(w),str(t),sys.argv[1]],text=True,input=data,capture_output=True,check=True)
            rows=list(csv.DictReader(p.stdout.splitlines()))
            assert len(rows)==len(bs)
            for i,(b,r)in enumerate(zip(bs,rows)):
                assert int(r['case'])==i and len(r['path'])==int(r['length']), (i,r['length'])
                check(list(b),r['path'],w)
                if b in dist:assert dist[b]==int(r['length']), (i,r['length'])
            print(w,t,len(rows),'ok',sum(int(r['expanded'])for r in rows))
