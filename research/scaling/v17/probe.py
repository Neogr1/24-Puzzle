from build import save,base
s=base.replace('    Answer solve(', '#include "../v16/features.h"\n#include "../v16/rank.h"\n    Answer solve(')
s=s.replace('            auto got=beam(rel,width,first,0,budget,variant,end,true,z);','''            Answer got;
            if(mode&&repair&&up>=20){
                const int style=mode%10;
                int narrow=max(32,width/(mode>=20?4:2));
                got=beam(rel,narrow,first,0,budget,variant,end,true,z);
                if(mode>=10&&mode<20&&!got.path.empty()&&int(got.path.size())<up){
                    // Accept any improvement in this family.
                }else{
                    auto x=features(rel,z,up,up+lhs+rhs,width,budget-up,first==0,model,lhs,rhs,j,ans.path);
                    float p=infer(tree0,x);
                    bool found=!got.path.empty(),shorter=found&&int(got.path.size())<up;
                    bool retry=style==1?p>0:style==2?p>.75f:style==3?found:
                               style==4?(!found&&p>0):style==5?(found||p>0):style==6?shorter:p>-.6f;
                    if(retry){
                        int limit=found?int(got.path.size()):budget;
                        auto next=beam(rel,width*(p>1.25f?2:1),first,0,limit,variant,end,true,z);
                        got.expanded+=next.expanded;
                        if(!next.path.empty())got.path=move(next.path);
                    }
                }
            }else got=beam(rel,width,first,0,budget,variant,end,true,z);''')
save(s,'retry')
