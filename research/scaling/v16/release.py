from gen import *
s=Path('fast.cpp').read_text().replace('    Answer solve(', '#include "features.h"\n#include "rank.h"\n    Answer solve(')
s=s.replace('            auto got=beam(rel,','''            if(mode==104&&repair&&up>=20){
                auto x=features(rel,z,up,up+lhs+rhs,width,budget-up,first==0,model,lhs,rhs,j,ans.path);
                if(infer(tree0,x)<0)width=max(32,width/2);
            }
            auto got=beam(rel,''')
s=s.replace('if(p.option!=0&&p.option!=5)return 2;', 'if(p.mode!=0&&p.mode!=5&&p.mode!=104)return 2;').replace('48-puzzle v11','48-puzzle v16')
save(s,'v16')
