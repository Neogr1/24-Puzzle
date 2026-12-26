from generate import save
from pathlib import Path
s=Path('../v11/v11.cpp').read_text().replace('struct Puzzle{','struct Puzzle{int mode=0;uint64_t left=0,total=0;').replace('p.option=stoi(argv[3]);','p.option=5;p.mode=stoi(argv[3]);')
s=s.replace('        Answer out;', '''        Answer out;
        int cap=width;
        const int policy=mode/10;
        const int param=mode%10;
        int bestScore=0;''')
s=s.replace('            if(int(keys.size())>width){','''            if(mode&&startZ>=0&&!keys.empty()){
                int left=upper-depth-2;
                int low=keys[0].score;
                for(auto& k:keys)low=min(low,k.score);
                int residual=(low-zero)-7850*left+max(0,left-50)*620;
                int shift=param*10000;
                // Positive residual suggests a low probability of improving the incumbent.
                if(policy==0)cap=residual>-shift?max(24,width/4):width;
                if(policy==1)cap=residual<-shift?max(24,width/4):width;
                if(policy==2)cap=left>shift/400?max(24,width/4):width;
                if(policy==3)cap=left<shift/400?max(24,width/4):width;
                if(policy==4){
                    cap=width;
                    if(residual>-shift)cap=max(24,width/3);
                    if(residual>0&&depth>=12&&left>45)return out;
                }
                if(policy==5){
                    if(depth==0)bestScore=low;
                    if(depth%10==0){
                        cap=bestScore-low<param*10000?max(24,width/4):width;
                        bestScore=low;
                    }
                }
            }
            if(int(keys.size())>cap){''').replace('keys.begin()+width,keys.end(),cmp);keys.resize(width);','keys.begin()+cap,keys.end(),cmp);keys.resize(cap);')
save(s,'adapt')
