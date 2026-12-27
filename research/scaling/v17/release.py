from build import base,save
s=base.replace('    Answer solve(', '#include "../v16/features.h"\n#include "../v16/rank.h"\n    Answer solve(')
s=s.replace('            auto got=beam(rel,','''            if(mode&&repair&&up>=20){
                const auto featuresAtCut=features(rel,z,up,up+lhs+rhs,width,budget-up,first==0,model,lhs,rhs,j,ans.path);
                const float score=infer(tree0,featuresAtCut);
                // Keep v15's schedule between the two thresholds.
                if(score<-.6f&&mode!=2)width=max(32,width/2);
                if(score>.7f&&mode!=1)width*=2;
            }
            auto got=beam(rel,''')
s=s.replace('if(p.option!=0&&p.option!=5)return 2;', 'if(p.mode<0||p.mode>3)return 2;').replace('48-puzzle v11','48-puzzle v17')
save(s,'v17')
