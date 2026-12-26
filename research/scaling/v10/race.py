from common import *
s=Path('wall.cpp').read_text().replace('to_string(option%10)','to_string(1)').replace('int mix=(p.option/10)%10;', 'int mix=3;')
i=s.index('            if((option/100')
s=s[:i]+'''            if(model==5&&option<100)model=7;
'''+s[s.index('            active=&ensemble[model];',i):]
s=s.replace('            if(int(keys.size())>width){','''            int fast=option%10;
            if(fast&&keys.size()>24&&((option/10)%10!=1||startZ>=0)){
                // The quality margin is relative to the leading state, independent of depth.
                int lead=keys.front().score;
                for(auto& k:keys)lead=min(lead,k.score);
                int gap=fast*3500;
                int minKeep=(option/10)%10==2?width/5:16;
                int liveCount=0;
                for(auto& k:keys)liveCount+=k.score<=lead+gap;
                if(liveCount>=minKeep&&liveCount<width){
                    erase_if(keys,[&](auto& k){return k.score>lead+gap;});
                }else if(liveCount<minKeep&&(int)keys.size()>minKeep){
                    auto cmp=[](const Pick& a,const Pick& b){return a.score!=b.score?a.score<b.score:a.hash<b.hash;};
                    nth_element(keys.begin(),keys.begin()+minKeep,keys.end(),cmp);keys.resize(minKeep);
                }
            }
            if(int(keys.size())>width){''')
Path('race.cpp').write_text(s)
