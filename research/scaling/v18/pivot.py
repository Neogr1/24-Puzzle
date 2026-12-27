import sys
sys.path.insert(0,'../v16')
from gen import base,save
s=base.replace('int side=0; auto& visited', '''int last=0,mark=root.score,prior=root.score;
        int type=mode/10%10,span=mode%10*3;
        bool dynamic=mode&&startZ>=0&&upper>36;
        if(mode/100==1&&upper<130)dynamic=false;
        if(mode/100==2&&upper>=130)dynamic=false;
        int side=0; auto& visited''')
s=s.replace('            if(flip)side^=1;', '''            if(dynamic&&depth>0){
                flip=false;
                if(depth-last>=span){
                    int delta=mark-prior;
                    // Flip the entire frontier, keeping independent histories on both ends.
                    flip=type==0||delta<span*(type==1?5600:type==2?7000:8200);
                    last=depth;mark=prior;
                }
            }
            if(flip)side^=1;''')
s=s.replace('            count=0;\n            for(auto k:keys){','''            count=0;
            prior=2147483647;
            for(auto k:keys){''')
s=s.replace('hist.push_back({a.trace','if(dynamic)prior=min(prior,e.score);\n                hist.push_back({a.trace')
assert 'prior=min' in s
save(s,'pivot')
