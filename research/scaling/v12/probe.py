from evaluate import *
boards,ref=public(7,root)
raw=''.join(' '.join(map(str,[i,*b]))+'\n'for i,b in enumerate(boards))
for k in [10,20,30,40]:
    p=subprocess.run(['/tmp/probe12',str(k)],input=raw,capture_output=True,text=True,check=True)
    data=[list(map(int,r.split(',')))for r in p.stdout.splitlines()]
    assert len(data)==500
    print(k,'mean MD, LC, forward excess, inverse excess',*[round(st.mean(a),3)for a in list(zip(*data))[1:]],'nonzero',sum(g>0 for _,_,_,g,h in data))
    if k==10:
        assert all(m+max(g,h)<=ref[i] for i,m,c,g,h in data)
        print('improves MD+LC',sum(m+max(g,h)>c for i,m,c,g,h in data))
