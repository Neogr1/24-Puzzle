from validate import shallow
from evaluate import *
for boards,ref in [shallow(7),public(7,root)]:
    data=''.join(' '.join(map(str,[i,*b]))+'\n'for i,b in enumerate(boards))
    p=subprocess.run(['/tmp/probe13'],input=data,capture_output=True,text=True,check=True)
    rows=[list(map(int,line.split()))for line in p.stdout.splitlines()]
    assert len(rows)==len(boards)
    for j,(i,m,c,f,g,h) in enumerate(rows):
        assert i==j and max(f,g)<=h and max(c,m+h)<=(ref[i] if len(boards)==500 else ref[boards[i]])
    print(len(rows),'MD LC four five combined LC4 LC45')
    print(*[round(st.mean(col),4)for col in zip(*[(m,c,m+f,m+g,m+h,max(c,m+f),max(c,m+h))for i,m,c,f,g,h in rows])])
    print('extra',sum(h>f for i,m,c,f,g,h in rows),'above LC4',sum(m+h>max(c,m+f)for i,m,c,f,g,h in rows))
