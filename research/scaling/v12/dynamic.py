from validate import shallow
from evaluate import *
for boards,ref in [shallow(7),public(7,root)]:
    data=''.join(' '.join(map(str,[i,*b]))+'\n'for i,b in enumerate(boards))
    p=subprocess.run(['/tmp/dynamic12'],input=data,capture_output=True,text=True,check=True)
    rows=[list(map(int,line.split()))for line in p.stdout.splitlines()]
    assert len(rows)==len(boards)
    for i,m,c,g,h,v in rows:
        assert m+max(g,h)<=(ref[i] if len(boards)==500 else ref[boards[i]])
    print(len(rows),'forward mean extra',st.mean(r[3]for r in rows),'best directional mean extra',st.mean(max(r[3:5])for r in rows),'beats forward LC',sum(m+max(g,h)>c for i,m,c,g,h,v in rows),'combined improvement',st.mean(max(0,m+max(g,h)-c)for i,m,c,g,h,v in rows),"beats dual LC",sum(m+max(g,h)>max(c,v) for i,m,c,g,h,v in rows),"combined dual improvement",st.mean(max(0,m+max(g,h)-max(c,v)) for i,m,c,g,h,v in rows))
