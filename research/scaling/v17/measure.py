from build import base,save
s=base.replace('Answer ans;passes=0;', 'Answer ans;passes=0;vector<uint64_t> shadow[2]={vector<uint64_t>(memo.size()),vector<uint64_t>(memo.size())};').replace('struct Puzzle{','struct Puzzle{int id=0;').replace('int passes;auto ans=', 'p.id=id;int passes;auto ans=')
s=s.replace('    Answer solve(', '#include "../v16/features.h"\n#include "../v16/rank.h"\n    Answer solve(')
s=s.replace('            if(!got.path.empty()){\n                got.path=head','''            if(repair&&up>=20&&left){
                float score=infer(tree0,features(rel,z,up,up+lhs+rhs,width,budget-up,first==0,model,lhs,rhs,j,ans.path));
                auto backup=left;auto gen=generation;
                auto gain=[&](const Answer& a){return a.path.empty()?0:max(0,up-int(a.path.size()));};
                cerr<<id<<","<<j<<","<<score<<","<<got.expanded<<","<<gain(got);
                for(int k=0;k<2;k++){
                    memo.swap(shadow[k]);left=10000000;
                    auto a=beam(rel,k?width*2:max(32,width/2),first,0,budget,variant,end,true,z);
                    memo.swap(shadow[k]);left=backup;generation=gen;
                    if(!a.path.empty()&&!replay(b,head+a.path+tail))throw logic_error("shadow");
                    cerr<<","<<a.expanded<<","<<gain(a);
                }
                cerr<<"\\n";
            }
            if(!got.path.empty()){
                got.path=head''')
save(s,'measure')
