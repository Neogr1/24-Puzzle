from gen import *
s=Path('fixedlearn.cpp').read_text().replace('#include "features.h"', '#include "features.h"\n#include "rank.h"')
i=s.index('            auto got=beam(rel,')
j=s.index('            if(!got.path.empty()){',i)
s=s[:i]+'''            auto got=beam(rel,width,first,0,budget,variant,end,true,z);
            if(repair&&left>0&&up>=20){
                auto feat=features(rel,z,up,up+lhs+rhs,width,budget-up,first==0,model,lhs,rhs,j,ans.path);
                auto saveLeft=left;auto saveGen=generation;
                static vector<uint64_t> shadow(memo.size());memo.swap(shadow);left=10000000;
                auto alt=beam(rel,max(32,width/2),first,0,budget,variant,end,true,z);
                memo.swap(shadow);left=saveLeft;generation=saveGen;
                if(!alt.path.empty()&&!replay(b,head+alt.path+tail))throw logic_error("counterfactual");
                cerr<<id<<" "<<j<<" "<<infer(tree0,feat)<<" "<<got.expanded<<" "<<alt.expanded
                    <<" "<<(got.path.empty()?0:up-int(got.path.size()))<<" "<<(alt.path.empty()?0:up-int(alt.path.size()))<<"\\n";
            }
'''+s[j:]
Path('fixedpair.cpp').write_text(s)
