import sys
sys.path.insert(0,'../v16')
from gen import base,save
s=base.replace('    Answer solve(', '#include "../v16/features.h"\n#include "../v16/rank.h"\n    Answer solve(')
s=s.replace('        int stall=0;', '''        int stall=0;
        int64_t credit=0;''')
s=s.replace('            auto got=beam(rel,','''            const int original=width;
            if(mode&&repair&&up>=20){
                auto x=features(rel,z,up,up+lhs+rhs,width,budget-up,first==0,model,lhs,rhs,j,ans.path);
                float p=infer(tree0,x);
                int policy=mode/10,scale=mode%10;
                float center=j<8?1.4f:j<16?.16f:j<32?-.55f:j<64?-1.02f:-1.65f;
                if(policy==1||policy==3||policy==5)p-=center;
                if(policy==6)p-=(center*.5f);
                if(policy==7)p-=center*.5f;
                if(policy==8)p=-p+center;
                float low=(scale==3||scale==4)?-.6f:0.f;
                float high=(scale==1||scale==3)?.7f:1.25f;
                if(p<low)width=max(32,width/(scale==5?4:2));
                if(p>high&&mode!=9){
                    int add=width*(scale==5?3:1);
                    if(policy==2||policy==3||policy==7)add=min(add,int(credit/max(1,up)));
                    width+=add;
                }
                if((policy==4||policy==5)&&j<16)width=original;
            }
            auto got=beam(rel,''')
s=s.replace('            if(!got.path.empty()){\n                got.path=head','''            if(mode&&repair){
                credit=max<int64_t>(0,credit+int64_t(got.expanded)*(original-width)/width);
            }
            if(!got.path.empty()){
                got.path=head''')
save(s,'reinvest')
