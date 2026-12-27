from bench import *
b=source('confirm')
rows=[]
for j,(i,v) in enumerate(list(b.items())[:24]):
    for mode in ([0,1] if j%2 else [1,0]):
        p=subprocess.run(['/tmp/pgo15' if mode else '/tmp/base','7','0.48','5'],input=' '.join(map(str,[i,1,*v]))+'\n',text=True,capture_output=True,check=True)
        r=next(csv.DictReader(p.stdout.splitlines()));check(v,r['path'],7)
        rows.append(dict(model=mode,**r))
with open('throughput.csv','w')as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
stats(rows)
