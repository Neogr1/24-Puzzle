"""Development-only component removals under a fixed expansion cap, one worker."""
from test import *
src=Path('v8.cpp').read_text()
src=src.replace('int option=0,early=0;', 'int option=0,early=0,remove=0;uint64_t runCount=0;')
src=src.replace('++out.expanded;', 'if(runCount>=2600000)return out; ++runCount;++out.expanded;')
src=src.replace('int cycle=option;', 'remove=option-1;runCount=0;int cycle=11;')
src=src.replace('// Revert to the shortest verified solution after a stall.', '''if(remove==1)early=0;
            if(remove==2)walk=0;
            if(remove==3)choice=0;
            if(remove==4)ranker=0;
            if(runCount>=2600000)break;''')
src=src.replace('if(!ans.path.empty()&&int(ans.path.size())>lb)polish(b,ans,end,passes);','')
Path('ablate.cpp').write_text(src)
subprocess.run(['g++','-std=c++20','-O3','-march=native','ablate.cpp','-o','/tmp/ablate'],check=True)
b,d=source(7,'short')
rows=[]
for a in range(5):
    seq=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n'for i in b)
    p=subprocess.run(['/tmp/ablate','7','30',str(a+1)],text=True,input=seq,capture_output=True,check=True)
    records=list(csv.DictReader(p.stdout.splitlines()))
    assert len(records)==len(b)
    for i,r in zip(b,records):
        assert int(r['case'])==i and int(r['expanded'])<=2600000 and int(r['length'])==len(r['path'])
        check(b[i],r['path'],7)
        rows.append(dict(removed=a,**r))
    print(a,st.mean(int(r['length'])for r in records),min(int(r['expanded'])for r in records),flush=True)
with open('ablation.csv','w')as f:
    out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');out.writeheader();out.writerows(rows)
