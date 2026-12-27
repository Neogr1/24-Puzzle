from gen import *
s=base.replace('    Answer solve(', '#include "features.h"\n#include "rank.h"\n    Answer solve(')
s=s.replace('            auto got=beam(rel,','''            if(mode&&repair&&up>=20){
                int variant=mode%10;
                auto x=features(rel,z,up,up+lhs+rhs,width,budget-up,first==0,model,lhs,rhs,j,ans.path);
                float logit=infer(tree0,x),cost=infer(tree1,x);
                int type=mode/10%10;
                float merit=logit-(type==2?.5f:type==3?1.f:0.f)*cost;
                float threshold=(variant-4)*.55f;
                if(type==4)merit=-merit;
                if(type==5)merit=-cost;
                if(type==6&&j<24)merit=100;
                if(type==7&&budget>up)merit=100;
                if(type==8&&budget<=up)merit=100;
                if(type==9)merit=j<12?100:-100;
                if(merit<threshold)width=max(32,width/(mode>=100?2:4));
            }
            auto got=beam(rel,''')
save(s,'allocate')
