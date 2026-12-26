from validate import shallow
from evaluate import *
for i in range(14):
    raw=Path(f'pdb/{i}.bin').read_bytes()
    packed=Path(f'pdb/{i}.2bit').read_bytes()
    assert len(raw)==49**4 and len(packed)==(49**4+3)//4
    for j in range(4):
        table=bytes(((x>>(2*j))&3)*2 for x in range(256))
        assert packed[:len(raw[j::4])].translate(table)==raw[j::4]
print('all entries match')
boards,dist=shallow(7)
data=''.join(' '.join(map(str,[i,*b]))+'\n'for i,b in enumerate(boards))
p=subprocess.run(['/tmp/probe12','10'],input=data,capture_output=True,text=True,check=True)
assert len(p.stdout.splitlines())==len(boards)
for i,line in enumerate(p.stdout.splitlines()):
    k,m,c,g,h=map(int,line.split(','))
    assert k==i and m+max(g,h)<=dist[boards[i]]
print('bound checked',len(boards))
for name,tag,arms in [('dynamic48','random275918',[0,551]),('adaptive32','dev2',[0,551,553,651,653]),('screen','dev',[0,10,11,14,21,23,31,41,111,121,131,141]),('select','dev2',[0,412,414,422,441,512,521,541,612,641]),('public41','p11',[0,11,641]),('random48','random845723',[0,641])]:
    b,d=source(7,tag)
    rows=list(csv.DictReader(open(name+'.csv')))
    assert len(rows)==len(b)*len(arms)
    assert {(int(r['case']),int(r['model']))for r in rows}=={(i,a)for i in b for a in arms}
    for r in rows:
        i=int(r['case'])
        assert len(r['path'])==int(r['length']) and float(r['seconds'])<5 and int(r['public'])==d[i]
        check(b[i],r['path'],7)
    print(name,len(rows),'paths ok')
    compare(rows,False)
