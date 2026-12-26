from evaluate import *
b,_=source(7,'p11')
out=[]
for row in csv.DictReader(open('../v12/public41.csv')):
    if int(row['model']):continue
    board=b[int(row['case'])].copy()
    z=board.index(48);chain=[board.copy()]
    for move in row['path']:
        q=z+dict(U=-7,D=7,L=-1,R=1)[move]
        board[q],board[z]=board[z],board[q];z=q
        chain.append(board.copy())
    assert board==list(range(49))
    for span in [32,64,128]:
        for lo in range(0,len(chain)-span,5):
            end=chain[lo+span]
            state=[end.index(t) for t in chain[lo]]
            out.append((span,state,chain[lo].index(48)))
data=''.join(' '.join(map(str,[i,*state,z]))+'\n'for i,(span,state,z)in enumerate(out))
p=subprocess.run(['/tmp/interval13'],input=data,capture_output=True,text=True,check=True)
rows=[list(map(int,line.split()))for line in p.stdout.splitlines()]
assert len(rows)==len(out)
for j,(i,m,c,f,g,h) in enumerate(rows):
    assert j==i and max(c,m+h)<=out[i][0]
for span in [32,64,128]:
    delta=[max(c,m+h)-max(c,m+f)for i,m,c,f,g,h in rows if out[i][0]==span]
    print(span,len(delta),sum(x>0 for x in delta),st.mean(delta))
