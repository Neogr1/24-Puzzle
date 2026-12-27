from gen import *
s=base.replace('    Answer solve(', '#include "features.h"\n    int id=0;\n    Answer solve(').replace('int passes;auto ans=', 'p.id=id;int passes;auto ans=')
s=s.replace('            if(!got.path.empty()){\n                got.path=head', '''            if(repair){
                auto feat=features(rel,z,up,up+lhs+rhs,width,budget-up,first==0,model,lhs,rhs,j,ans.path);
                int gain=got.path.empty()?0:up-int(got.path.size());
                cerr<<id<<" "<<got.expanded<<" "<<gain<<" "<<(!got.path.empty());
                for(auto f:feat)cerr<<" "<<f;
                cerr<<"\\n";
            }
            if(!got.path.empty()){
                got.path=head''')
save(s,'learn')
