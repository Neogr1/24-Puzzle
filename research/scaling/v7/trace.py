"""Paired 24-pass ablation on development inputs, without the final local polish."""
from run import *
src=Path('v7.cpp').read_text().replace('j<100;j++','j<24;j++')
src=src.replace('if(!ans.path.empty()&&int(ans.path.size())>lb)polish(b,ans,end,passes);','')
src=src.replace('++passes;ans.expanded+=got.expanded;', '''if(j>=4){
                int before=ans.path.size();
                int after=got.path.empty()?before:int(got.path.size());
                cerr<<"step,"<<j<<","<<before<<","<<after<<","<<(!got.path.empty()&&got.path!=ans.path)<<","<<(lhs-rhs)<<","<<got.expanded<<"\\n";
            }
            ++passes;ans.expanded+=got.expanded;''')
Path('trace.cpp').write_text(src)
subprocess.run(['g++','-O3','-march=native','-std=c++20','trace.cpp','-o','/tmp/trace7'],check=True)
states,d=read(7,'next')
with open('passes.csv','w')as f:
    print('case,plan,step,before,after,changed,cut,expanded',file=f)
    for i,b in list(states.items())[:24]:
        for plan in [0,13,14]:
            seq=' '.join(map(str,[i,1,*b]))+'\n'
            res=subprocess.run(['/tmp/trace7','7','30',str(plan)],text=True,capture_output=True,input=seq,check=True)
            r=list(csv.DictReader(res.stdout.splitlines()))[0]
            check(b,r['path'],7)
            assert int(r['passes'])==24
            for line in res.stderr.splitlines():
                if line.startswith('step,'):print(i,plan,line[5:],sep=',',file=f)
