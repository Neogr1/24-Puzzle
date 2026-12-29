from pathlib import Path
r=Path('research/vector24');q=Path('experiment/research/relay')
s=(q/'fork.hpp').read_text()
s=s[s.index('template<bool Cache='):]
s=s.replace('Answer forked(', 'Answer wave(int lag,')
s=s[:s.index('        for(auto& n:layer){')]+(r/'expand.inc').read_text()+s[s.index('        int keep=width;'):]
s=s.replace('if(mode==31||mode==36)','if(mode==31)').replace('else if(save.origin==start','else if(mode==32&&save.origin==start')
s=s.replace('if(mode==36&&depth<64)','if(false)')
(q/'wave.hpp').write_text((r/'wave.hpp').read_text()+s)
s=(q/'fork.cpp').read_text()
s=s.replace('struct Trial {','#include "wave.hpp"\nstatic int lag=0;\nstruct Trial {')
s=s.replace('        return moving::run<true>(*atlas,b,t.width','''        if(lag)return moving::wave<true>(lag,cache,0,0,0,*atlas,b,t.width,t.first,t.period,upper+t.slack,end,score);
        return moving::run<true>(*atlas,b,t.width''')
s=s.replace('    if(t.method>=31){','''    if(t.method>=31){
        if(lag)return moving::wave<true>(lag,cache,t.method,0,0,*atlas,b,t.width,t.first,t.period,upper,end,&learned_pass);''')
s=s.replace('    if(t.method==27)', '''    if(t.method==18)return search(&smooth1);
    if(t.method==19)return search(&smooth3);
    if(t.method==27)''')
s=s.replace('int a=j;', '''int a=(j+offset)%trials.size();
        lag=trials[a].slack;''')
s=s.replace('auto t=trials[a];','auto t=trials[a];t.slack=0;')
s=s.replace('#include "live.hpp"','#include "fast.hpp"')
s=s.replace('timed(rows,j,h,trials,out);','''lag=trials[0].slack;
                trials[0].slack=0;
                timed(rows,j,h,trials,out);''')
s=s.replace('if(rows.empty()||(trials.empty()&&conf!="prior"))','if(rows.empty()||trials.empty())')
(q/'pipe.cpp').write_text(s)
s=(q/'live.hpp').read_text()
s=s.replace('                return moving::run<true>', '''                if(lag)return moving::wave<true>(lag,cache,0,0,0,*atlas,c.b,p.w,p.f,p.p,path.empty()?181:int(path.size()),end,score);
                return moving::run<true>''')
s=s.replace('int tag=100;', '''int openingBest=path.size();
        auto openTime=-seconds_left(start);
        auto openNodes=expanded;
        int tag=100;
        std::string track;
        int split=-1;
        if(menu.front().method==-15||menu.front().method==-14){
            for(auto t:menu)if(t.method>=0&&(tag-100)<t.cut)++tag;
            split=menu.front().first;
            tag=100;
        }''')
s=s.replace('        for(auto t:menu){\n            if(t.method<0)continue;', '''        for(int index=0;index<int(menu.size());++index){
            auto t=menu[index];
            if(t.method<0)continue;
            if(split>=0){
                bool ok=false;
                int lead=menu[0].period,lim=menu[0].width;
                switch(split){
                    case 0:ok=four>=lim;break;
                    case 1:ok=seed-four>=lim;break;
                    case 2:ok=openingBest-lower>=lim;break;
                    case 3:ok=seed-openingBest>=lim;break;
                    case 4:ok=four-openingBest>=lim;break;
                    case 5:ok=openingBest>=lim;break;
                    case 6:ok=int(openTime*1000)>=lim;break;
                    case 7:ok=lower>=lim;break;
                    case 8:ok=(seed==four&&four>=lim);break;
                }
                if((index<=lead)!=ok)continue;
            }''')
s=s.replace('            take(attempt(c.b,t,int(path.size()),end),tag++);','''            auto prev=int(path.size());
            auto a=attempt(c.b,t,prev,end);
            take(a,tag++);
            track+=std::to_string(index)+"="+std::to_string(a.moves.size())+"/"+std::to_string(a.expanded)+" ";''')
s=s.replace('path,began,updates','path,began,seed,four,opening,open_s,open_nodes,track,updates').replace("<<began<<','<<updates","<<began<<','<<seed<<','<<four<<','<<openingBest<<','<<openTime<<','<<openNodes<<','<<track<<','<<updates")
s=s.replace('            for(auto t:menu)if(t.method>=0&&(tag-100)<t.cut)++tag;','')
(q/'fast.hpp').write_text(s)
